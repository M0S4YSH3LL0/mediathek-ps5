#!/usr/bin/env bash
# Mediathek - Makes the NTFS disk images the reader's tests read (tests/fixtures/ntfs).
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Needs mkntfs, ntfs-3g (it mounts an image file through FUSE, no root), sfdisk, mkfs.exfat,
# setfattr and python3: on Debian the ntfs-3g, fdisk, exfatprogs and attr packages. The tests
# do not need any of them: the images are committed, packed by tools/pack-sparse-image.py.
#
#   whole.sparse   NTFS on the whole disk, 512-byte clusters, a sparse file in hundreds of
#                  pieces (an attribute list with extension records)
#   mbr63.sparse   an MBR, one NTFS partition at sector 63 (not 4 KiB aligned)
#   gpt.sparse     a GPT, one NTFS partition at sector 2048, 4 KiB clusters
#   exfat.sparse   an MBR, one exFAT partition (type 7 too): there is no NTFS on it
#
# Each NTFS volume holds the same folders (see fill below); the tests know their contents.
#
# Usage: tools/make-ntfs-fixtures.sh [out-dir]   (default tests/fixtures/ntfs)

set -euo pipefail
root=$(cd "$(dirname "$0")/.." && pwd)
out=${1:-$root/tests/fixtures/ntfs}
export PATH="$PATH:/sbin:/usr/sbin"
for tool in mkntfs ntfs-3g fusermount sfdisk mkfs.exfat setfattr python3; do
    command -v "$tool" >/dev/null || { echo "make-ntfs-fixtures: $tool is missing" >&2; exit 1; }
done
work=$(mktemp -d)
mounted=""
cleanup() {
    [[ -n "$mounted" ]] && fusermount -u "$mounted" 2>/dev/null || true
    rm -rf "$work"
}
trap cleanup EXIT
mkdir -p "$out"

# pattern <file> <size> <seed>: every byte of 512-byte block k is (k * 7 + seed) % 251 + 1, so a
# misplaced piece shows in a byte-for-byte test and the packed image stays small.
pattern() {
    python3 -c 'import sys; n, s = int(sys.argv[2]), int(sys.argv[3]); open(sys.argv[1], "wb").write(bytes(((i // 512) * 7 + s) % 251 + 1 for i in range(n)))' "$@"
}

# fill <mount point> <fragment?>
fill() {
    local m=$1 fragment=$2
    mkdir -p "$m/Movies" "$m/TVShows/Night Shift" "$m/Big Folder" "$m/Ünïcödé" "$m/Packed"
    pattern "$m/Movies/Blue Harbor (2011).mkv" 307200 1
    pattern "$m/Movies/Blue Harbor (2011).jpg" 5120 2
    printf '1\n00:00:01,000 --> 00:00:02,000\nHallo\n' >"$m/Movies/Blue Harbor (2011).de.srt"
    pattern "$m/TVShows/Night Shift/S01E01.mkv" 20480 3
    for i in $(seq 1 60); do echo "file $i" >"$m/Big Folder/file_$i.txt"; done
    printf 'hello\n' >"$m/tiny.txt"
    printf 'uni\n' >"$m/Ünïcödé/ファイル.txt"
    printf 'gone\n' >"$m/gone.txt"
    rm "$m/gone.txt" # a deleted name must not be listed
    # The compressed flag on the folder makes ntfs-3g compress what is written into it.
    setfattr -h -v 0x00000800 -n system.ntfs_attrib_be "$m/Packed"
    head -c 65536 /dev/zero >"$m/Packed/c.mkv"
    if [[ "$fragment" == 1 ]]; then
        # frag.bin: one cluster written at every other place, the last first. Each piece is a
        # run of its own with a hole between, and each lies before the previous one on the
        # disk (negative steps in the run list): 899 runs, more than one file record holds, so
        # an attribute list with extension records. Block k holds the pattern for even k,
        # zeros for odd k; the size is 899 clusters.
        python3 - "$m/frag.bin" <<'PY'
import os, sys
pieces, cluster, seed = 900, 512, 5
fd = os.open(sys.argv[1], os.O_WRONLY | os.O_CREAT, 0o644)
for k in range(pieces - 2, -1, -2):
    os.pwrite(fd, bytes([((k * 7 + seed) % 251) + 1]) * cluster, k * cluster)
    os.fsync(fd)
os.close(fd)
PY
    fi
}

# volume <file> <bytes> <cluster> <hidden sectors> <fragment?>
volume() {
    local file=$1 size=$2 cluster=$3 hidden=$4 fragment=$5
    truncate -s "$size" "$file"
    mkntfs -F -Q -q -c "$cluster" -s 512 -p "$hidden" -H 0 -S 0 -L MTTEST "$file" 2>/dev/null
    mkdir -p "$work/mnt"
    ntfs-3g -o compression "$file" "$work/mnt"
    mounted="$work/mnt"
    fill "$work/mnt" "$fragment"
    fusermount -u "$work/mnt"
    mounted=""
}

# disk <out> <bytes> <sfdisk script> <partition start sector> <partition file>
disk() {
    local file=$1 size=$2 table=$3 start=$4 part=$5
    truncate -s "$size" "$file"
    printf '%s\n' "$table" | sfdisk -q "$file" >/dev/null 2>&1
    dd if="$part" of="$file" bs=512 seek="$start" conv=notrunc status=none
}

volume "$work/whole.img" $((8 << 20)) 512 0 1
volume "$work/part63.img" $((4 << 20)) 512 63 0
disk "$work/mbr63.img" $((63 * 512 + (4 << 20))) 'start=63, size=8192, type=7' 63 "$work/part63.img"
volume "$work/partgpt.img" $((4 << 20)) 4096 2048 0
disk "$work/gpt.img" $((8 << 20)) "$(printf 'label: gpt\nstart=2048, size=8192, type=EBD0A0A2-B9E5-4433-87C0-68B6B72699C7')" 2048 "$work/partgpt.img"
truncate -s $((4 << 20)) "$work/partexfat.img"
mkfs.exfat -q "$work/partexfat.img" >/dev/null 2>&1 || mkfs.exfat "$work/partexfat.img" >/dev/null
disk "$work/exfat.img" $((6 << 20)) 'start=2048, size=8192, type=7' 2048 "$work/partexfat.img"

for name in whole mbr63 gpt exfat; do
    python3 "$root/tools/pack-sparse-image.py" "$work/$name.img" "$out/$name.sparse"
done
ls -l "$out"
