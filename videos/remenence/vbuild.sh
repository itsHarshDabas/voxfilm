#!/bin/bash
# usage: videos/remenence/vbuild.sh <seq>   -> bin/rem_<seq>
# Compiles engine/ + kits/ ONCE (shared, locked), then common/*.cpp and <seq>/*.cpp incrementally, links bin/rem_<seq>.
# Use JOBS=1 or 2 when other agents are rendering (4-core machine shared by everyone).
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd); SEQ=${1:?seq dir name}; J=${JOBS:-2}
T=$ROOT/third/oidn; FL="-O3 -march=native -ffast-math -fno-finite-math-only -std=c++20 -fopenmp -I$T/include -DVF_ROOT=\"$ROOT\" -I$ROOT/engine -I$ROOT/kits -I$HERE/common -I$HERE/$SEQ"
LIBS="-L$T/lib -lOpenImageDenoise -lembree4 -ldl -Wl,-rpath,$T/lib"
CORE=$ROOT/obj/rem_core; mkdir -p "$CORE" "$ROOT/obj/rem_$SEQ" "$ROOT/bin"
comp(){ # src obj
  if [ ! -f "$2" ] || [ "$1" -nt "$2" ] || [ -n "$(find $3 -maxdepth 1 \( -name '*.h' -o -name '*.inl' \) -newer "$2" 2>/dev/null)" ]; then echo "  $(basename "$1")"; g++ $FL -c "$1" -o "$2.tmp" && mv "$2.tmp" "$2"; fi; }
export -f comp; export FL
( flock 9
  ls $ROOT/engine/*.cpp $ROOT/kits/*.cpp | xargs -P"$J" -I{} bash -c 'f={}; comp "$f" "'"$CORE"'/$(basename $(dirname $f))_$(basename ${f%.cpp}).o" "'"$ROOT/engine $ROOT/kits"'"'
) 9>"$CORE/.lock"
O=$ROOT/obj/rem_$SEQ
ls $HERE/common/*.cpp $HERE/$SEQ/*.cpp 2>/dev/null | xargs -r -P"$J" -I{} bash -c 'f={}; comp "$f" "'"$O"'/$(basename $(dirname $f))_$(basename ${f%.cpp}).o" "'"$ROOT/engine $ROOT/kits $HERE/common $HERE/$SEQ"'"'
g++ -fopenmp $CORE/*.o $(ls $O/*.o) -o "$ROOT/bin/rem_$SEQ" $LIBS
echo "built $ROOT/bin/rem_$SEQ"
