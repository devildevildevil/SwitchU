#!/bin/bash
# Gets wolfSSL, the library syncSU speaks TLS 1.3 with. Syncthing takes nothing older, and the libraries of devkitPro can't do it.
set -e
V=5.9.6; SUM=e22c032dd03c637f27907b56284d5f17cd3d811ec149fe25cefc6909179a56a2
D="$(cd "$(dirname "$0")/.." && pwd)/third/wolfssl"; [ -f "$D/.v$V" ] && exit 0
T=$(mktemp -d); curl -fsSL -o "$T/w.tgz" "https://github.com/wolfSSL/wolfssl/archive/refs/tags/v$V-stable.tar.gz"
echo "$SUM  $T/w.tgz" | sha256sum -c - >/dev/null
rm -rf "$D"; mkdir -p "$D"; tar -xzf "$T/w.tgz" -C "$T"; S="$T/wolfssl-$V-stable"; mkdir -p "$D/src" "$D/wolfcrypt"; cp -r "$S/wolfssl" "$D/"; cp "$S"/src/*.c "$D/src/"; mkdir -p "$D/wolfcrypt/src"; cp "$S"/wolfcrypt/src/*.c "$S"/wolfcrypt/src/*.i "$D/wolfcrypt/src/" 2>/dev/null || true; cp "$S/COPYING" "$D/"; touch "$D/.v$V"; rm -rf "$T"
