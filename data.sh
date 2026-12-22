#!/bin/sh
# 3D models -> rendered frames -> tile streams -> ROM banks
set -e
cd "$(dirname "$0")"; mkdir -p gen
O="-O3 -march=native -ffast-math -w"
python3 -c "
import sys;sys.path.insert(0,'tools');from pal import P
open('gen/pal.bin','wb').write(bytes(v for p in P for c in p for v in c))"
gcc $O tools/world.c -o tools/world -lm; gcc $O tools/cars.c -o tools/cars -lm; g++ -O3 -march=native -w tools/enc.cpp -o tools/enc
bash tools/render.sh; tools/cars
E="ham=3 hamr=5 minor=4 minor3=14 th0=90 th1=60 capt=30 capc=146 $ENC"
tools/enc $E >/dev/null; cp gen/combos.txt gen/combos1.txt; DUMP=1 FIXC=1 tools/enc $E | tail -3; python3 tools/pack.py
