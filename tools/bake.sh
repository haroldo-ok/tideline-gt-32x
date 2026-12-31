#!/bin/sh
# geometry, models, scenery, skies, palettes and font -> gen/*.c
set -e
cd "$(dirname "$0")/.."; mkdir -p gen
sed -e 's/^#define VIEW 130/#define VIEW 170/' -e 's/^int main/static int wmain/' -e 's#"raster.h"#"../tools/raster.h"#' tools/world.c > gen/world_h.h
gcc -O2 -w tools/nodes.c -o gen/nodes -lm; gen/nodes
python3 tools/dump.py; python3 tools/tpal.py; python3 tools/skybake.py; python3 tools/font.py
g++ -O2 -w -std=c++17 tools/bake.cpp -o gen/bake; gen/bake
