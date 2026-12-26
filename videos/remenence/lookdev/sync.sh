#!/bin/bash
# build the dev tree; if it links, copy it into common/ and verify the official build
set -e; cd "$(dirname "$0")"; ./ldbuild.sh | tail -1
cp dev/rem.h dev/rem_geo.h dev/rem_mats.h dev/rem_int.h dev/*.cpp ../common/
cd .. && JOBS=${JOBS:-2} ./vbuild.sh lookdev | tail -1
