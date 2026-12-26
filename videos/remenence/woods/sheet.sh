#!/bin/bash
# usage: woods/sheet.sh SHOT t1 t2 ... [-- extra args]  -> renders/wsheet_SHOT.png (check renders, one at a time)
cd "$(dirname "$0")/.."; S=$1; shift; TS=(); while [ $# -gt 0 ] && [ "$1" != "--" ]; do TS+=("$1"); shift; done; [ "${1:-}" = "--" ] && shift
F=(); for t in "${TS[@]}"; do ./render.sh woods $S check t=$t "$@" >/dev/null 2>&1 || echo "fail t=$t"; F+=(renders/check_${S}_${t}.png); done
montage "${F[@]}" -tile 2x -geometry +2+2 -background '#222' renders/wsheet_$S.png && echo renders/wsheet_$S.png
