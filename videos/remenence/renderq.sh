#!/bin/bash
# sequential final render queue; skips shots already rendered
cd "$(dirname "$0")"
Q="open T01;open T02;carnival T03;carnival T04;carnival T05;carnival T06 mblur=1 shutter=1;open T07;open T08;carnival T09;carnival T10;carnival T11;woods T12;woods T13;woods T14;woods T15;woods T16;woods T17;woods T18;woods T19;home T21;home T22;home T23;home T24;home T25;home T26 mblur=1;home T27 mblur=1;home T28 mblur=1"
IFS=';'; for job in $Q; do IFS=' ' read -r seq shot extra <<< "$job"; [ -s renders/$shot.mp4 ] && continue
  echo "$(date +%T) start $shot"; s=$(date +%s); ./render.sh $seq $shot final $extra > renders/log_$shot.txt 2>&1 || echo "FAIL $shot"; echo "$(date +%T) done $shot $(( $(date +%s)-s ))s"; done
echo ALLDONE
