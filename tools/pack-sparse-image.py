#!/usr/bin/env python3
# Mediathek - Packs a disk image into the small ".sparse" form the NTFS tests read.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later
#
# A fresh NTFS volume is mostly zeros, and its journal is one byte over and over, so an
# 8 MB test disk keeps under a few hundred KB of real content. The tests read the packed form
# back (tests/unit/sparse_image.hpp), so no compression library is needed:
#
#   "MTSPARSE1\n"  u64 size of the image
#   then runs of 512-byte sectors, all little-endian:
#     u64 first sector, u32 count, u8 kind
#     kind 0: u8 fill    every byte of the run is `fill`
#     kind 1: count * 512 bytes of data
#   A sector not in any run is zeros.
#
# Usage: pack-sparse-image.py <image> <out.sparse>

import struct
import sys

SECTOR = 512


def uniform(sector):
    first = sector[0]
    return first if sector.count(first) == SECTOR else None


def pack(image):
    out = bytearray(b"MTSPARSE1\n")
    out += struct.pack("<Q", len(image))
    count = len(image) // SECTOR
    i = 0
    while i < count:
        sector = image[i * SECTOR:(i + 1) * SECTOR]
        fill = uniform(sector)
        if fill == 0:
            i += 1
            continue
        start = i
        if fill is not None:
            while i < count and uniform(image[i * SECTOR:(i + 1) * SECTOR]) == fill:
                i += 1
            out += struct.pack("<QIBB", start, i - start, 0, fill)
            continue
        while i < count and uniform(image[i * SECTOR:(i + 1) * SECTOR]) is None:
            i += 1
        out += struct.pack("<QIB", start, i - start, 1)
        out += image[start * SECTOR:i * SECTOR]
    return bytes(out)


def main():
    if len(sys.argv) != 3:
        sys.exit("usage: pack-sparse-image.py <image> <out.sparse>")
    with open(sys.argv[1], "rb") as source:
        image = source.read()
    if len(image) % SECTOR:
        sys.exit("pack-sparse-image: the image is not a whole number of sectors")
    with open(sys.argv[2], "wb") as target:
        target.write(pack(image))


if __name__ == "__main__":
    main()
