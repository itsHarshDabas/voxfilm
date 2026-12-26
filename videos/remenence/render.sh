#!/bin/bash
# FINAL / CHECK renders with the trailer's standard settings. Active picture is 2.39:1; the edit upscales to 1920x804 and letterboxes to 1080.
# usage: render.sh <seq> <SHOT> final  -> renders/<SHOT>.mp4   (1280x536, aa=6, final preset; the director runs these)
#        render.sh <seq> <SHOT> check t=1.2 -> renders/check_<SHOT>_<t>.png (640x268 still, 2 threads) for look checks
#        render.sh <seq> <SHOT> mid t=1.2   -> renders/mid_<SHOT>_<t>.png (1280x536 still) for review / timing
set -euo pipefail
HERE=$(cd "$(dirname "$0")" && pwd); ROOT=$(cd "$HERE/../.." && pwd); SEQ=$1; SHOT=$2; MODE=${3:-check}; shift 3 || true
mkdir -p "$HERE/renders"; B=$ROOT/bin/rem_$SEQ
case $MODE in
 final) nice -n 5 "$B" "$SHOT" w=1280 h=536 aa=6 preset=final mp4="$HERE/renders/$SHOT.mp4" crf=14 v=1 "$@";;
 mid)   T=$(echo "$@" | grep -o 't=[0-9.]*' | cut -d= -f2); OMP_NUM_THREADS=${OMP_NUM_THREADS:-4} nice -n 10 "$B" "$SHOT" w=1280 h=536 aa=6 spp=6 "$@" out="$HERE/renders/mid_${SHOT}_${T:-0}.png";;
 *)     T=$(echo "$@" | grep -o 't=[0-9.]*' | cut -d= -f2); OMP_NUM_THREADS=${OMP_NUM_THREADS:-2} nice -n 15 "$B" "$SHOT" w=640 h=268 aa=4 spp=4 "$@" out="$HERE/renders/check_${SHOT}_${T:-0}.png";;
esac
