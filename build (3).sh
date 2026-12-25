#!/usr/bin/env bash
# Build Sigma AutoRun Killer (single x86 build, runs on 32- and 64-bit Windows).
#
# Toolchain, first one found wins:
#   1. mingw-w64 i686 (CC / WINDRES can be overridden)
#   2. zig cc (ZIG=/path/to/zig, zig 0.14+ ships a resource compiler as "zig rc")
#
# Output: build/Sigma-AutoRun-Killer-4.2.1.exe
#         dist/Sigma-AutoRun-Killer-4.2.1.zip
set -euo pipefail
cd "$(dirname "$0")"

APP=Sigma-AutoRun-Killer
VER=4.2.1
OUT=$APP-$VER.exe

SRC=src/main.c
RCFILE=src/app.rc

LIBS="-lcomctl32 -lole32 -luuid -lshlwapi -lcomdlg32 -lgdi32 -luser32"
LDFLAGS="-Wl,--subsystem,windows,--major-subsystem-version,6,--minor-subsystem-version,1"

CC=${CC:-i686-w64-mingw32-gcc}
WINDRES=${WINDRES:-i686-w64-mingw32-windres}

mkdir -p build dist

if command -v "$CC" >/dev/null 2>&1; then
  echo "== toolchain: mingw-w64 i686 ($CC)"
  "$WINDRES" -I. -i "$RCFILE" -o build/app.res.o
  "$CC" -std=c11 -O2 -s -Wall -o "build/$OUT" "$SRC" build/app.res.o $LDFLAGS $LIBS
elif [ -n "${ZIG:-}" ] && command -v "$ZIG" >/dev/null 2>&1; then
  echo "== toolchain: zig cc ($("$ZIG" version))"
  "$ZIG" rc /c 65001 /i . /fo build/app.res "$RCFILE"
  "$ZIG" cc -target x86-windows-gnu -std=c11 -O2 -static -s -Wall \
    $LDFLAGS -o "build/$OUT" "$SRC" build/app.res $LIBS
else
  echo "No toolchain found. Install mingw-w64 (i686) or set ZIG=/path/to/zig" >&2
  exit 1
fi

echo "== built: build/$OUT"
ls -l "build/$OUT"

cp -f README.md build/
cp -f LICENSE build/LICENSE.txt
rm -f "dist/$APP-$VER.zip"
( cd build && zip -q -9 "../dist/$APP-$VER.zip" "$OUT" README.md LICENSE.txt )
echo "== packaged: dist/$APP-$VER.zip"
