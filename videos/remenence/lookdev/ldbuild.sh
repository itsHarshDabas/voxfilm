#!/bin/bash
# lookdev private build: lookdev/dev/*.cpp (WIP common implementation) + lookdev/*.cpp -> bin/rem_lookdev. Does not touch common/.
set -euo pipefail
HERE=$(cd "$(dirname "$0")/.." && pwd); ROOT=$(cd "$HERE/../.." && pwd); J=${JOBS:-2}
T=$ROOT/third/oidn; FL="-O3 -march=native -ffast-math -fno-finite-math-only -std=c++20 -fopenmp -I$T/include -DVF_ROOT=\"$ROOT\" -I$ROOT/engine -I$ROOT/kits -I$HERE/lookdev/dev -I$HERE/lookdev"
LIBS="-L$T/lib -lOpenImageDenoise -lembree4 -ldl -Wl,-rpath,$T/lib"
CORE=$ROOT/obj/rem_core; O=$ROOT/obj/rem_lookdev_dev; mkdir -p "$O"
for f in $HERE/lookdev/dev/*.cpp $HERE/lookdev/*.cpp; do o=$O/$(basename $(dirname $f))_$(basename ${f%.cpp}).o
  if [ ! -f "$o" ] || [ "$f" -nt "$o" ] || [ -n "$(find $HERE/lookdev/dev $HERE/lookdev -maxdepth 1 -name '*.h' -newer "$o")" ]; then echo "  $(basename $f)"; (nice g++ $FL -c "$f" -o "$o.tmp" && mv "$o.tmp" "$o") & fi
  while [ $(jobs -r | wc -l) -ge $J ]; do sleep .2; done
done; wait
OBJS=""; for f in $HERE/lookdev/dev/*.cpp $HERE/lookdev/*.cpp; do OBJS="$OBJS $O/$(basename $(dirname $f))_$(basename ${f%.cpp}).o"; done; g++ -fopenmp $CORE/*.o $OBJS -o "$ROOT/bin/rem_lookdev" $LIBS && echo "built $ROOT/bin/rem_lookdev"
