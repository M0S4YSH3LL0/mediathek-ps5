#!/usr/bin/env bash
# ps5-native-app-boilerplate - Linux/WSL native dependency bootstrapper.
# Copyright (C) 2026 BlackBearReloaded
# SPDX-License-Identifier: GPL-3.0-or-later
#
# Fetches the public PS5 payload SDK and static zlib into the ignored cache.

set -euo pipefail

root=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")/.." && pwd)
cache="$root/.deps/native"
sdk="$cache/ps5-payload-sdk"
zlib_directory="$cache/zlib"
zlib_root="$zlib_directory/root"
zlib_version="1.3.2"
zlib_source="$zlib_directory/zlib-$zlib_version"
zlib_archive="$zlib_directory/zlib-$zlib_version.tar.gz"
zlib_stamp="$zlib_root/.source-version"
sdk_url="https://github.com/ps5-payload-dev/sdk/releases/download/v0.50/ps5-payload-sdk.zip"
sdk_hash="2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2"
# The helpers' startup code (crt1.o), newer than v0.50: that one stops on firmware 14.23 and up.
# Remove crt_* and the step that uses them when the pinned SDK release has this commit.
crt_commit="dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0"
crt_url="https://github.com/ps5-payload-dev/sdk/archive/$crt_commit.tar.gz"
crt_hash="f7c0c8f221c4634355576b4e12d83bda072df0f0614e77147828bc43c6cb1955"
zlib_urls=(
    "https://github.com/madler/zlib/releases/download/v$zlib_version/zlib-$zlib_version.tar.gz"
    "https://zlib.net/fossils/zlib-$zlib_version.tar.gz"
)
zlib_hash="bb329a0a2cd0274d05519d61c667c062e06990d72e125ee2dfa8de64f0119d16"
sdk_stamp="$sdk/.source-sha256"
sdk_pin="$sdk_hash $crt_hash"
skip_sdk=false

if [[ ${1:-} == "--skip-sdk" ]]; then
    skip_sdk=true
elif [[ $# -ne 0 ]]; then
    echo "usage: tools/setup-native-dependencies.sh [--skip-sdk]" >&2
    exit 2
fi

for command in wget unzip sha256sum tar make; do
    command -v "$command" >/dev/null || {
        echo "missing required command: $command" >&2
        exit 2
    }
done
compiler=$(command -v clang-${LLVM_VERSION:-19} || command -v clang || true)
archiver=$(command -v llvm-ar-${LLVM_VERSION:-19} || command -v llvm-ar || command -v ar || true)
ranlib=$(command -v llvm-ranlib-${LLVM_VERSION:-19} || command -v llvm-ranlib || command -v ranlib || true)
[[ -n $compiler && -n $archiver && -n $ranlib ]] || {
    echo "clang, an archive tool, and ranlib are required to build zlib" >&2
    exit 2
}

mkdir -p "$cache"
# An SDK without the stamp of the pinned archive is from an older pin: replace it.
if ! $skip_sdk && [[ ! -x "$sdk/bin/prospero-lld" ||
    ! -f $sdk_stamp || $(<"$sdk_stamp") != "$sdk_pin" ]]; then
    echo "==> [deps] Installing the pinned PS5 payload SDK" >&2
    archive="$cache/ps5-payload-sdk.zip"
    temporary="$archive.download"
    wget -q "$sdk_url" -O "$temporary"
    printf '%s  %s\n' "$sdk_hash" "$temporary" | sha256sum --check --strict
    mv "$temporary" "$archive"
    rm -rf -- "$sdk"
    unzip -q -o "$archive" -d "$cache"
    echo "==> [deps] Building the startup code of SDK commit ${crt_commit:0:7}" >&2
    crt_archive="$cache/ps5-payload-sdk-crt.tar.gz"
    crt_source="$cache/sdk-$crt_commit"
    wget -q "$crt_url" -O "$crt_archive.download"
    printf '%s  %s\n' "$crt_hash" "$crt_archive.download" | sha256sum --check --strict
    mv "$crt_archive.download" "$crt_archive"
    rm -rf -- "$crt_source"
    tar -xzf "$crt_archive" -C "$cache"
    make -C "$crt_source/crt" LLVM_CONFIG="$sdk/bin/prospero-llvm-config" crt1.o >&2
    cp "$crt_source/crt/crt1.o" "$sdk/target/lib/crt1.o"
    rm -rf -- "$crt_source"
    printf '%s\n' "$sdk_pin" >"$sdk_stamp"
fi
if ! $skip_sdk && [[ ! -x "$sdk/bin/prospero-lld" || ! -d "$sdk/target/include" ]]; then
    echo "the pinned PS5 payload SDK is incomplete" >&2
    exit 2
fi

zlib_library=$(find "$zlib_root" -type f -name libz.a -print -quit 2>/dev/null || true)
if [[ -z $zlib_library || ! -f $zlib_root/usr/include/zlib.h ||
    ! -f $zlib_stamp || $(<"$zlib_stamp") != "$zlib_version" ]]; then
    echo "==> [deps] Building pinned zlib $zlib_version from source" >&2
    mkdir -p "$zlib_directory"
    if [[ -f $zlib_archive ]] &&
        ! printf '%s  %s\n' "$zlib_hash" "$zlib_archive" |
            sha256sum --check --strict >/dev/null 2>&1; then
        rm -f -- "$zlib_archive"
    fi
    # Two official sources of the same archive: a mirror that answers with
    # something else (a block page, a truncated file) is skipped, not trusted.
    for url in "${zlib_urls[@]}"; do
        [[ ! -f $zlib_archive ]] || break
        if wget -q "$url" -O "$zlib_archive.download" &&
            printf '%s  %s\n' "$zlib_hash" "$zlib_archive.download" |
            sha256sum --check --strict >/dev/null 2>&1; then
            mv "$zlib_archive.download" "$zlib_archive"
        else
            echo "==> [deps] $url did not deliver the pinned archive" >&2
            rm -f -- "$zlib_archive.download"
        fi
    done
    [[ -f $zlib_archive ]] || {
        echo "zlib $zlib_version could not be downloaded" >&2
        exit 2
    }
    printf '%s  %s\n' "$zlib_hash" "$zlib_archive" | sha256sum --check --strict >/dev/null
    rm -rf -- "$zlib_source" "$zlib_root"
    tar -xzf "$zlib_archive" -C "$zlib_directory"
    mkdir -p "$zlib_root"
    jobs=${BUILD_JOBS:-$(nproc 2>/dev/null || printf '2')}
    (
        cd "$zlib_source"
        CC="$compiler" AR="$archiver" RANLIB="$ranlib" ./configure --static --prefix=/usr
        make -j "$jobs" CC="$compiler" AR="$archiver" RANLIB="$ranlib"
        make DESTDIR="$zlib_root" install
    ) >"$zlib_directory/build.log"
    printf '%s\n' "$zlib_version" >"$zlib_stamp"
    zlib_library=$(find "$zlib_root" -type f -name libz.a -print -quit 2>/dev/null || true)
fi
if [[ -z $zlib_library ]]; then
    echo "the pinned native zlib archive was not found after compilation" >&2
    exit 2
fi

printf 'SDK_ROOT=%s\nZLIB_INCLUDE=%s\nZLIB_ARCHIVE=%s\n' \
    "$sdk" "$zlib_root/usr/include" "$zlib_library"
