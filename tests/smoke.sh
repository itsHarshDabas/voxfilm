#!/bin/bash
# Quick check after changing the engine: template build, a still, a few film frames, and the switch to the CPU when the GPU fails.
set -euo pipefail
cd "$(dirname "$0")/.."; OUT=$(mktemp -d); trap 'rm -rf "$OUT"' EXIT
./build.sh template bin/smoke
./bin/smoke HELLO t=1 w=180 spp=4 out="$OUT/still.png"
./bin/smoke HELLO preset=preview f0=24 f1=29 w=180 mp4="$OUT/clip.mp4"
size=$(ffprobe -v error -select_streams v -count_frames -show_entries stream=width,height,nb_read_frames -of csv=p=0 "$OUT/clip.mp4")
[ "$size" = 180,320,6 ] || { echo "FAIL: unexpected clip $size"; exit 1; }
luma=$(ffmpeg -v error -i "$OUT/still.png" -vf scale=1:1,format=gray -f rawvideo - | od -An -tu1 | tr -d ' ')
[ "$luma" -gt 3 ] && [ "$luma" -lt 250 ] || { echo "FAIL: still is blank (mean $luma)"; exit 1; }
# the card is lost halfway: the CPU must take over, and its frames must be the ones a CPU render gives
V="HELLO preset=preview f0=24 f1=27 w=180"
./bin/smoke $V gpu=0 dir="$OUT/cpu" >/dev/null
VF_EMU_FAIL=75 ./bin/smoke $V gpu=emu dir="$OUT/lost" > "$OUT/lost.txt"
at=$(sed -n 's/^the GPU failed at frame \([0-9]*\),.*/\1/p' "$OUT/lost.txt")
[ -n "$at" ] || { echo "FAIL: the CPU did not take over"; cat "$OUT/lost.txt"; exit 1; }
for f in $(seq "$at" 27); do cmp "$OUT/cpu/000$f.png" "$OUT/lost/000$f.png" || { echo "FAIL: frame $f differs after the CPU took over"; exit 1; }; done
[ "$at" -gt 24 ] || { echo "FAIL: the card was lost before a frame was done, change VF_EMU_FAIL"; exit 1; }
echo "PASS"
