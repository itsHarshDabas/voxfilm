#!/bin/bash
# Quick check after changing the engine: builds the template and renders a still and a few film frames at low resolution.
set -euo pipefail
cd "$(dirname "$0")/.."; OUT=$(mktemp -d); trap 'rm -rf "$OUT"' EXIT
./build.sh template bin/smoke
./bin/smoke HELLO t=1 w=180 spp=4 out="$OUT/still.png"
./bin/smoke HELLO preset=preview f0=24 f1=29 w=180 mp4="$OUT/clip.mp4"
size=$(ffprobe -v error -select_streams v -count_frames -show_entries stream=width,height,nb_read_frames -of csv=p=0 "$OUT/clip.mp4")
[ "$size" = 180,320,6 ] || { echo "FAIL: unexpected clip $size"; exit 1; }
luma=$(ffmpeg -v error -i "$OUT/still.png" -vf scale=1:1,format=gray -f rawvideo - | od -An -tu1 | tr -d ' ')
[ "$luma" -gt 3 ] && [ "$luma" -lt 250 ] || { echo "FAIL: still is blank (mean $luma)"; exit 1; }
echo "PASS"
