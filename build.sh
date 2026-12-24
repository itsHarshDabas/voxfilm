#!/bin/bash
# usage: [ARCH=native] ./build.sh [shots-dir] [out-binary]     default: examples -> bin/render
# Compiles engine/ + kits/ + every .cpp in shots-dir, incrementally. Each output binary has its own object directory.
set -euo pipefail
START=$PWD; SHOTS=$(realpath "${1:-$(dirname "$0")/examples}"); OUT=${2:-}
case "$OUT" in "") ;; /*) ;; *) OUT=$START/$OUT;; esac
cd "$(dirname "$0")"; ROOT=$PWD; OUT=${OUT:-$ROOT/bin/render}
T=$ROOT/third/oidn; INC="-I$T/include"; LIBS="-L$T/lib -lOpenImageDenoise -lembree4 -ldl -Wl,-rpath,$T/lib"
case "$(uname -s)" in
  MINGW*|MSYS*) # MSYS2 UCRT64, libraries from pacman. GCC on Win64 only keeps the stack 16-byte aligned, so aligned AVX spills would crash.
    INC="-Wa,-muse-unaligned-vector-move"; LIBS="-lOpenImageDenoise -lembree4";;
  *) [ -d "$T/lib" ] || { echo "run ./setup.sh first"; exit 1; };;
esac
O=$ROOT/obj/$(echo -n "$OUT|$SHOTS|${ARCH:-native}" | md5sum | cut -c1-12); mkdir -p "$O" "$(dirname "$OUT")"
export O FL="-O3 -march=${ARCH:-native} -ffast-math -fno-finite-math-only -std=c++20 -fopenmp $INC -I$ROOT/engine -I$ROOT/kits -I$SHOTS"
export HDRS="$ROOT/engine $ROOT/kits $SHOTS"
one(){ f=$1; o=$O/$(basename "$(dirname "$f")")_$(basename "${f%.cpp}").o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ -n "$(find $HDRS -maxdepth 1 \( -name '*.h' -o -name '*.inl' \) -newer "$o")" ]; then
    echo "  $(basename "$f")"; g++ $FL -c "$f" -o "$o" || { rm -f "$o"; exit 255; }; fi; echo "$o" >> "$O/list"; }
export -f one; : > "$O/list"
ls "$ROOT"/engine/*.cpp "$ROOT"/kits/*.cpp "$SHOTS"/*.cpp | xargs -P"$(nproc)" -I{} bash -c 'one {}'
g++ -fopenmp $(sort "$O/list") -o "$OUT" $LIBS
echo "built $OUT"
