#!/bin/sh
# record each part of a tune on its own from the real ROM: solo.sh <menu entry 0-3>
P=../dl/picodrive/picodrive_libretro.so; mkdir -p shots/solo
{ echo "run 130"; for n in 9 11 6; do echo "tap start"; echo "until state = $n 90"; done; i=0; while [ $i -lt $1 ]; do echo "tap down"; i=$((i+1)); done; echo "wav v"; echo "run 5900"; echo wavend; } > shots/solo.txt
for p in lead echo harm chord bass psg drums ""; do SOLO=$p python3 tools/fmmusic.py >/dev/null; make >/dev/null 2>&1; obj/harness $P rom/TidelineGT.32x shots/solo.txt shots/solo | grep FAIL; mv shots/solo/v.raw shots/solo/$1_${p:-mix}.raw; done
