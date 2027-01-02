/* Mediathek - Folder scanner payload: lists the movies folders for the app.
 * Copyright (C) 2026 BlackBearReloaded
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * Mediathek is a sandboxed title: it can open a file whose path it knows but
 * cannot list a folder. This payload runs outside the sandbox (the app sends
 * it to the ELF loader on port 9021), listens on 127.0.0.1:9791 for one
 * connection from the app, walks the movies and series folders on the internal
 * drive and on USB and extended storage, and sends back what it found:
 *
 *   App    -> "SCAN\n"
 *   Helper -> "mediathek-index 1\n"
 *             "T\t<seconds>\n"        when this scan started
 *             "R\t<path>\n"           a movies or series folder that exists
 *             "V\t<path>\t<size>\t<mtime>\n"
 *             "I\t<path>\t\t<size>\t<mtime>\n"  a picture beside a video
 *             "S\t<path>\t\t<size>\t<mtime>\n"  a subtitle file beside a video
 *             "end\n"
 *
 *   App    -> "GET <have_size> <have_mtime> <path>\n"   (for each I or S)
 *   Helper -> "SAME\n"                                  (unchanged copy)
 *          or "OK <size>\n" + <size> bytes
 *          or "ERR <errno>\n"
 *
 * The folders the viewer added in Settings come inside this file: the app
 * writes them into extra_roots (below) before it sends the payload.
 *
 * Nothing is written to disk: the app saves the index and its copies of small
 * pictures and subtitles in its own writable storage (/download0/hui). That
 * works whether the title lives in /data/homebrew, on USB/extended storage, or
 * on a read-only mount (e.g. Kraken Mount). GET only serves I/S files found by
 * the preceding SCAN.
 */

#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#define SCAN_PORT 9791 /* kScanHelperPort in src/platform/ps5/scanner.cpp */
#define WAIT_SECONDS 30

#define MAX_DEPTH 6 /* folder levels below a root; the same as kMaxDepth in library.cpp */
#define MAX_VIDEOS 20000
#define MAX_ART 6000
#define MAX_IMAGE_BYTES (8u << 20)
#define MAX_SUBTITLE_BYTES (2u << 20)

typedef struct art_entry {
  char *path;
  uint64_t size;
  int64_t mtime;
  uint32_t max_bytes;
} art_entry_t;

static long g_videos, g_art, g_next_art;
static art_entry_t g_art_list[MAX_ART];
static int g_broken;

static int
send_all(int s, const void *data, size_t size) {
  const uint8_t *p = data;
  while (size > 0) {
    const ssize_t sent = send(s, p, size, 0);
    if (sent < 0 && errno == EINTR)
      continue;
    if (sent <= 0) {
      g_broken = 1;
      return -1;
    }
    p += sent;
    size -= (size_t)sent;
  }
  return 0;
}

static int
send_str(int s, const char *text) {
  return send_all(s, text, strlen(text));
}

static int
read_line(int s, char *out, size_t capacity) {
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
  if (n + 1 >= capacity)
    return -1;
  out[n] = 0;
  return 0;
}

static const char *VIDEO_EXT[] = {".mkv", ".mp4", ".m4v", ".mov", ".avi", ".wmv", ".ts", ".m2ts", ".mpg", ".mpeg", ".webm", ".flv", ".vob", ".ogv", 0};
static const char *IMAGE_EXT[] = {".jpg", ".jpeg", ".png", 0};
static const char *SUBTITLE_EXT[] = {".srt", 0};

static const char *
extension(const char *name) {
  const char *dot = strrchr(name, '.');
  return dot ? dot : "";
}

static int
has_ext(const char *name, const char *const *list) {
  const char *ext = extension(name);
  for (int i = 0; list[i]; i++)
    if (!strcasecmp(ext, list[i])) return 1;
  return 0;
}

static int
remember_art(const char *path, const struct stat *st, uint32_t max_bytes) {
  if (g_art >= MAX_ART)
    return -1;
  const size_t len = strlen(path) + 1;
  char *copy = malloc(len);
  if (!copy)
    return -1;
  memcpy(copy, path, len);
  g_art_list[g_art].path = copy;
  g_art_list[g_art].size = (uint64_t)st->st_size;
  g_art_list[g_art].mtime = (int64_t)st->st_mtime;
  g_art_list[g_art].max_bytes = max_bytes;
  g_art++;
  return 0;
}

static const art_entry_t *
find_art(const char *path) {
  if (g_art == 0)
    return NULL;
  /* The app asks for files in the order SCAN listed them; start there. */
  for (long i = 0; i < g_art; i++) {
    const long idx = (g_next_art + i) % g_art;
    if (strcmp(g_art_list[idx].path, path) == 0) {
      g_next_art = (idx + 1) % g_art;
      return &g_art_list[idx];
    }
  }
  return NULL;
}

static void
free_art(void) {
  for (long i = 0; i < g_art; i++) {
    free(g_art_list[i].path);
    g_art_list[i].path = NULL;
  }
  g_art = 0;
  g_next_art = 0;
}

static void
walk(int s, const char *dir, int depth) {
  if (g_broken)
    return;
  DIR *d = opendir(dir);
  if (!d) return;
  struct dirent *e;
  while (!g_broken && (e = readdir(d))) {
    if (e->d_name[0] == '.') continue; /* ., .., and hidden files such as ._name from a Mac */
    char path[1200];
    const int plen = snprintf(path, sizeof path, "%s/%s", dir, e->d_name);
    if (plen < 0 || (size_t)plen >= sizeof path) continue;
    struct stat st;
    if (stat(path, &st)) continue;
    if (S_ISDIR(st.st_mode)) {
      if (depth < MAX_DEPTH) walk(s, path, depth + 1);
      continue;
    }
    if (!S_ISREG(st.st_mode) || st.st_size < 0) continue;
    char line[1400];
    if (has_ext(e->d_name, VIDEO_EXT)) {
      if (g_videos >= MAX_VIDEOS) continue;
      const int n = snprintf(line, sizeof line, "V\t%s\t%llu\t%lld\n", path,
                             (unsigned long long)st.st_size, (long long)st.st_mtime);
      if (n > 0 && (size_t)n < sizeof line) {
        send_all(s, line, (size_t)n);
        g_videos++;
      }
    } else if (has_ext(e->d_name, IMAGE_EXT) && (uint64_t)st.st_size <= MAX_IMAGE_BYTES) {
      if (remember_art(path, &st, MAX_IMAGE_BYTES) == 0) {
        const int n = snprintf(line, sizeof line, "I\t%s\t\t%llu\t%lld\n", path,
                               (unsigned long long)st.st_size, (long long)st.st_mtime);
        if (n > 0 && (size_t)n < sizeof line) send_all(s, line, (size_t)n);
      }
    } else if (has_ext(e->d_name, SUBTITLE_EXT) && (uint64_t)st.st_size <= MAX_SUBTITLE_BYTES) {
      if (remember_art(path, &st, MAX_SUBTITLE_BYTES) == 0) {
        const int n = snprintf(line, sizeof line, "S\t%s\t\t%llu\t%lld\n", path,
                               (unsigned long long)st.st_size, (long long)st.st_mtime);
        if (n > 0 && (size_t)n < sizeof line) send_all(s, line, (size_t)n);
      }
    }
  }
  closedir(d);
}

/* A USB or extended drive ignores letter case, so ".../movies" and
 * ".../Movies" can be one folder; scanning it twice would list every film
 * twice (and count it twice). Roots are told apart by device and inode. */
#define MAX_ROOTS 256 /* 132 of our own, and up to 8 extra folders on 12 drives */
static dev_t g_root_dev[MAX_ROOTS];
static ino_t g_root_ino[MAX_ROOTS];
static int g_roots;

static void
scan_root(int s, const char *root) {
  if (g_broken)
    return;
  struct stat st;
  if (stat(root, &st) || !S_ISDIR(st.st_mode)) return;
  for (int i = 0; i < g_roots; i++)
    if (g_root_dev[i] == st.st_dev && g_root_ino[i] == st.st_ino) return;
  if (g_roots < MAX_ROOTS) {
    g_root_dev[g_roots] = st.st_dev;
    g_root_ino[g_roots] = st.st_ino;
    g_roots++;
  }
  char line[1200];
  const int n = snprintf(line, sizeof line, "R\t%s\n", root);
  if (n > 0 && (size_t)n < sizeof line) send_all(s, line, (size_t)n);
  walk(s, root, 1);
}

/* The extra folders, one a line after the mark, then a zero. The app finds
 * the mark in this file's bytes and writes the lines (embed_helper_roots() in
 * src/media/scan_folders.cpp; the mark and the size are the same there). It is
 * volatile so the compiler cannot take the empty block as a constant: it is
 * changed after the build. */
#define EXTRA_MARK "MT-EXTRA-ROOTS-1\n"
#define EXTRA_SIZE 20480
volatile char extra_roots[EXTRA_SIZE] = EXTRA_MARK;

static void
scan_extra(int s) {
  char root[1024];
  size_t n = 0;
  int too_long = 0;
  for (size_t i = sizeof EXTRA_MARK - 1; i < EXTRA_SIZE; i++) {
    if (g_broken)
      break;
    const char c = extra_roots[i];
    if (c == '\n' || c == 0) {
      root[n] = 0;
      if (n && !too_long) scan_root(s, root);
      n = 0;
      too_long = 0;
      if (!c) break;
    } else if (n < sizeof root - 1) {
      root[n++] = c;
    } else {
      too_long = 1;
    }
  }
}

#ifndef MT_TEST_ROOT
/* The movies and series folders looked for on every drive: 12 drives of 11 stay within MAX_ROOTS.
 * The app tells a series folder by its name (is_series_folder() in src/media/library.cpp). */
static const char *const MOVIE_FOLDERS[] = {"movies",   "Movies", "mediathek/movies", "mediathek/Movies",
                                            "tvshows",  "TVShows", "TV Shows",        "series",
                                            "Series",   "mediathek/tvshows",          "mediathek/series",
                                            0};

static void
scan_drive(int s, const char *drive) {
  for (int i = 0; MOVIE_FOLDERS[i]; i++) {
    char root[64];
    snprintf(root, sizeof root, "%s/%s", drive, MOVIE_FOLDERS[i]);
    scan_root(s, root);
  }
}
#endif

static void
send_index(int s) {
  char line[64];
  send_str(s, "mediathek-index 1\n");
  const int n = snprintf(line, sizeof line, "T\t%lld\n", (long long)time(NULL));
  if (n > 0 && (size_t)n < sizeof line) send_all(s, line, (size_t)n);
#ifdef MT_TEST_ROOT
  scan_root(s, MT_TEST_ROOT); /* PC test build: one folder, no console */
#ifdef MT_TEST_ROOT_ALIAS
  scan_root(s, MT_TEST_ROOT_ALIAS); /* the same folder under another name */
#endif
#else
  /* the same folders, in the same order, as default_roots() in src/media/library.cpp */
  scan_drive(s, "/data");
  scan_drive(s, "");
  for (int i = 0; i < 8; i++) {
    char drive[32];
    snprintf(drive, sizeof drive, "/mnt/usb%d", i);
    scan_drive(s, drive);
  }
  for (int i = 0; i < 2; i++) {
    char drive[32];
    snprintf(drive, sizeof drive, "/mnt/ext%d", i);
    scan_drive(s, drive);
  }
#endif
  scan_extra(s);
  send_str(s, "end\n");
}

static void
send_art(int s, const char *args) {
  char *end = NULL;
  const long long have_size = strtoll(args, &end, 10);
  if (!end || *end != ' ') {
    send_str(s, "ERR 22\n");
    return;
  }
  const long long have_mtime = strtoll(end + 1, &end, 10);
  if (!end || *end != ' ' || end[1] == 0) {
    send_str(s, "ERR 22\n");
    return;
  }
  const art_entry_t *entry = find_art(end + 1);
  if (!entry) {
    send_str(s, "ERR 2\n");
    return;
  }
  if (have_size >= 0 && (uint64_t)have_size == entry->size && have_mtime >= entry->mtime) {
    send_str(s, "SAME\n");
    return;
  }
  const int fd = open(entry->path, O_RDONLY);
  if (fd < 0) {
    char reply[32];
    snprintf(reply, sizeof reply, "ERR %d\n", errno);
    send_str(s, reply);
    return;
  }
  struct stat st;
  if (fstat(fd, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 0 ||
      (uint64_t)st.st_size > entry->max_bytes) {
    close(fd);
    send_str(s, "ERR 22\n");
    return;
  }
  char header[48];
  const int hlen = snprintf(header, sizeof header, "OK %llu\n", (unsigned long long)st.st_size);
  if (hlen < 0 || (size_t)hlen >= sizeof header || send_all(s, header, (size_t)hlen) != 0) {
    close(fd);
    return;
  }
  uint64_t left = (uint64_t)st.st_size;
  char buf[16384];
  while (left > 0) {
    const size_t want = left < sizeof buf ? (size_t)left : sizeof buf;
    const ssize_t got = read(fd, buf, want);
    if (got < 0 && errno == EINTR)
      continue;
    if (got <= 0 || send_all(s, buf, (size_t)got) != 0) {
      /* Short read after header: close the socket so the app drops the copy. */
      g_broken = 1;
      break;
    }
    left -= (uint64_t)got;
  }
  close(fd);
}

static void
serve(int s) {
  char line[1400];
  if (read_line(s, line, sizeof line) != 0 || strcmp(line, "SCAN") != 0)
    return;
  send_index(s);
  while (!g_broken && read_line(s, line, sizeof line) == 0) {
    if (strncmp(line, "GET ", 4) == 0)
      send_art(s, line + 4);
    else
      break;
  }
}

int
main(void) {
  signal(SIGPIPE, SIG_IGN); /* don't die if the app hangs up mid-send */
  const int listener = socket(AF_INET, SOCK_STREAM, 0);
  if (listener < 0)
    return 1;
  const int yes = 1;
  setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
  struct sockaddr_in address;
  memset(&address, 0, sizeof address);
  address.sin_family = AF_INET;
  address.sin_port = htons(SCAN_PORT);
  address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); /* never reachable from the network */
  if (bind(listener, (struct sockaddr *)&address, sizeof address) != 0 ||
      listen(listener, 1) != 0) {
    close(listener); /* another scan helper is still waiting for the app */
    return 0;
  }
  struct pollfd wait = {listener, POLLIN, 0};
  int s = -1;
  if (poll(&wait, 1, WAIT_SECONDS * 1000) > 0)
    s = accept(listener, NULL, NULL);
  close(listener);
  if (s < 0)
    return 0;
  serve(s);
  close(s);
  free_art();
  return 0;
}
