#!/bin/sh
# where do the cycles go? needs the profiling PicoDrive build. WAITS=1 adds an estimated cache/bus model
for w in "" 1; do for t in prof prof2; do echo "== waits='$w' $t"; env ${w:+WAITS=1} NODRC=1 obj/harness ../dl/pdprof/picodrive_libretro.so rom/TidelineGT.32x tests/$t.txt shots/rom | tail -1; python3 tests/prof.py; done; done
