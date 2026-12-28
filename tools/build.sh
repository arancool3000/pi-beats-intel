#!/usr/bin/env bash
# build.sh - builds every tool as a stand-alone 64-bit ARM program (no libraries needed) and packs ../dist/pi-fast.tar.gz
# Needs, on a 64-bit ARM Linux computer: gcc make ed python3, and libdeflate.a (Debian and Ubuntu: libdeflate-dev). DEFLATE=folder if it is elsewhere.
set -e; cd "$(dirname "$0")"; o=$(mktemp -d); mkdir -p "$o/pi-fast"; p=$o/pi-fast; W="-O2 -static -pthread -Wno-misleading-indentation"
gcc $W -march=armv8-a+crypto -mtune=cortex-a76 -o "$p/khsum" khsum.c sha2tuned.S
gcc $W -march=armv8-a -mtune=cortex-a76 -o "$p/psearch" psearch.c
gcc $W -march=armv8-a -mtune=cortex-a76 -o "$p/fz" fz.c ${DEFLATE:+-L"$DEFLATE"} -ldeflate
tar xzf ../faster-bc/bc-1.07.1.tar.gz -C "$o"; cp ../faster-bc/fastnum.h "$o/bc-1.07.1/lib/"; python3 ../faster-bc/patch.py "$o/bc-1.07.1/lib/number.c"
( cd "$o/bc-1.07.1"; ./configure MAKEINFO=true CFLAGS="-O3 -std=gnu89 -march=armv8-a -mtune=cortex-a76" LDFLAGS=-static >/dev/null 2>&1; { make -C lib && make -C bc; } >make.log 2>&1 || { tail -n 5 make.log; exit 1; }; cp bc/bc "$p/fastbc"; cp COPYING "$p/COPYING-bc" )
strip "$p/khsum" "$p/psearch" "$p/fz" "$p/fastbc"; cp ../LICENSE "$p/LICENSE"
mkdir -p ../dist; tar --sort=name --owner=0 --group=0 --numeric-owner --mtime=2026-12-28 -C "$o" -cf - pi-fast | gzip -9n > ../dist/pi-fast.tar.gz; ls -l "$p" | awk 'NR>1{print $5,$9}'; sha256sum ../dist/pi-fast.tar.gz; rm -rf "$o"
