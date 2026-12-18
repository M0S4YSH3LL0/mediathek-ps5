/* Mediathek - Disk reader payload: raw blocks of USB disks for the app's NTFS reader.
 * Copyright (C) 2026 BlackBearReloaded
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * The console mounts exFAT and FAT32 USB drives, not NTFS: an NTFS drive is only a raw disk,
 * /dev/daN, and the app's sandbox has no disk nodes at all. This payload runs as root (the app
 * sends it to the ELF loader on port 9021), opens a disk read-only and hands the app raw blocks
 * over a socket on 127.0.0.1. The app reads NTFS itself (src/media/ntfs_volume.cpp); this side
 * knows nothing about file systems. The protocol is EVO Player's (helpers/ntfs_helper.c,
 * github.com/sainsaji/EVO-PLAYER-PS5, by sainsaji, GPL-3.0-or-later) on a port of its own, so
 * both apps can be installed.
 *
 * On 127.0.0.1:9790, one request per connection:
 *   "LIST\n"     -> "da0 da1\n"   the whole disks, then the connection closes
 *   "OPEN daN\n" -> "OK\n" or "ERR <errno>\n"; then any number of reads:
 *       request  u64 offset, u32 length (little-endian; both multiples of 4096, the length
 *                at most 1 MiB + 4 KiB)
 *       reply    i32 n (bytes, or -errno), then the n bytes
 * Only whole disks open ("da" and digits), and never for writing.
 *
 * One copy at a time: a second cannot take the port and ends. It ends by itself 30 s after
 * its last client has gone, so it does not outlive the app.
 */

#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

#define PORT 9790 /* kDiskHelperPort in src/platform/ps5/disk_helper.cpp */
#ifndef DEV_DIR
#define DEV_DIR "/dev" /* a PC test build points it at a folder of image files */
#endif
#define ALIGN 4096u
#define MAX_READ ((1u << 20) + ALIGN)
#define IDLE_SECONDS 30

static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static int clients;
static time_t last_active;

static void touch(int delta) {
  pthread_mutex_lock(&lock);
  clients += delta;
  last_active = time(NULL);
  pthread_mutex_unlock(&lock);
}

static int send_all(int s, const void *data, size_t size) {
  const uint8_t *p = data;
  while (size) {
    const ssize_t sent = send(s, p, size, 0);
    if (sent < 0 && errno == EINTR)
      continue;
    if (sent <= 0)
      return -1;
    p += sent;
    size -= (size_t)sent;
  }
  return 0;
}

static int receive_all(int s, void *data, size_t size) {
  uint8_t *p = data;
  while (size) {
    const ssize_t got = recv(s, p, size, 0);
    if (got < 0 && errno == EINTR)
      continue;
    if (got <= 0)
      return -1;
    p += got;
    size -= (size_t)got;
  }
  return 0;
}

static int read_line(int s, char *out, size_t capacity) {
  size_t n = 0;
  while (n + 1 < capacity) {
    char c;
    const ssize_t got = recv(s, &c, 1, 0);
    if (got < 0 && errno == EINTR)
      continue;
    if (got <= 0)
      return -1;
    if (c == '\n')
      break;
    out[n++] = c;
  }
  out[n] = 0;
  return 0;
}

/* "da" and digits: a whole USB disk, nothing else. */
static int disk_name(const char *name) {
  if (strncmp(name, "da", 2) != 0 || name[2] == 0)
    return 0;
  for (const char *p = name + 2; *p; p++)
    if (*p < '0' || *p > '9')
      return 0;
  return strlen(name) < 16;
}

static void list_disks(int s) {
  char out[512];
  size_t n = 0;
  DIR *dir = opendir(DEV_DIR);
  if (dir) {
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
      if (!disk_name(entry->d_name))
        continue;
      const int written = snprintf(out + n, sizeof out - n, "%s%s", n ? " " : "", entry->d_name);
      if (written < 0 || (size_t)written >= sizeof out - n - 1)
        break;
      n += (size_t)written;
    }
    closedir(dir);
  }
  out[n++] = '\n';
  send_all(s, out, n);
}

static void serve_disk(int s, const char *name) {
  char path[sizeof DEV_DIR + 32], reply[32];
  if (!disk_name(name)) {
    send_all(s, "ERR 22\n", 7);
    return;
  }
  snprintf(path, sizeof path, "%s/%s", DEV_DIR, name);
  const int fd = open(path, O_RDONLY);
  if (fd < 0) {
    const int n = snprintf(reply, sizeof reply, "ERR %d\n", errno);
    send_all(s, reply, (size_t)n);
    return;
  }
  uint8_t *buffer = malloc(MAX_READ);
  if (!buffer) {
    send_all(s, "ERR 12\n", 7);
    close(fd);
    return;
  }
  send_all(s, "OK\n", 3);
  uint8_t request[12];
  while (receive_all(s, request, sizeof request) == 0) {
    uint64_t offset = 0;
    uint32_t length = 0;
    for (int i = 0; i < 8; i++)
      offset |= (uint64_t)request[i] << (8 * i);
    for (int i = 0; i < 4; i++)
      length |= (uint32_t)request[8 + i] << (8 * i);
    int32_t got = 0;
    if (length > MAX_READ || (offset % ALIGN) != 0 || (length % ALIGN) != 0) {
      got = -EINVAL;
    } else if (lseek(fd, (off_t)offset, SEEK_SET) != (off_t)offset) {
      got = -errno;
    } else {
      while ((uint32_t)got < length) {
        const ssize_t r = read(fd, buffer + got, length - (uint32_t)got);
        if (r < 0 && errno == EINTR)
          continue;
        if (r < 0) {
          if (!got)
            got = -errno;
          break;
        }
        if (r == 0)
          break;
        got += (int32_t)r;
      }
    }
    const uint8_t header[4] = {(uint8_t)got, (uint8_t)(got >> 8), (uint8_t)(got >> 16),
                               (uint8_t)(got >> 24)};
    if (send_all(s, header, 4) != 0 || (got > 0 && send_all(s, buffer, (size_t)got) != 0))
      break;
    touch(0);
  }
  free(buffer);
  close(fd);
}

static void *client(void *argument) {
  const int s = (int)(intptr_t)argument;
  char line[64];
  if (read_line(s, line, sizeof line) == 0) {
    if (strcmp(line, "LIST") == 0)
      list_disks(s);
    else if (strncmp(line, "OPEN ", 5) == 0)
      serve_disk(s, line + 5);
  }
  close(s);
  touch(-1);
  return NULL;
}

int main(void) {
  const int listener = socket(AF_INET, SOCK_STREAM, 0);
  if (listener < 0)
    return 1;
  const int yes = 1;
  setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  struct sockaddr_in address;
  memset(&address, 0, sizeof address);
  address.sin_family = AF_INET;
  address.sin_port = htons(PORT);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* never reachable from the network */
  if (bind(listener, (struct sockaddr *)&address, sizeof address) != 0 || listen(listener, 8) != 0) {
    close(listener); /* another copy is serving */
    return 0;
  }
  touch(0);
  for (;;) {
    struct pollfd wait = {listener, POLLIN, 0};
    if (poll(&wait, 1, 1000) > 0) {
      const int s = accept(listener, NULL, NULL);
      if (s >= 0) {
        touch(+1);
        pthread_t thread;
        if (pthread_create(&thread, NULL, client, (void *)(intptr_t)s) == 0) {
          pthread_detach(thread);
        } else {
          close(s);
          touch(-1);
        }
      }
    }
    pthread_mutex_lock(&lock);
    const int idle = clients == 0 && time(NULL) - last_active >= IDLE_SECONDS;
    pthread_mutex_unlock(&lock);
    if (idle)
      break;
  }
  close(listener);
  return 0;
}
