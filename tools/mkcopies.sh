#!/bin/sh
# turns the original SMS model sources into headers whose polygons are captured instead of rasterised
cd "$(dirname "$0")"
sed -e '/#include "raster.h"/d' -e 's/^#define VIEW 130/#define VIEW 170/' -e 's/^int main/static int wmain/' \
 -e 's/^static void box(\(.*\)){$/static void box(\1){grp(5);/' \
 -e 's/^static void obj(int t/static void obj(int,const Node*,int,int);static void chev(const Node*,int,int);\nstatic void obj_(int t/' \
 -e 's/^static void chev(const Node\*n/static void chev_(const Node*n/' \
 -e 's/^static void cone(\(.*\)){for/static void cone(\1){grp(n);for/' -e 's/^static void rock(\(.*\)){for/static void rock(\1){grp(7);for/' \
 -e 's/^static void q4(V a,V b,V c,V d,int m){/static void q4(V a,V b,V c,V d,int m){/' world.c > ../gen/world_cap.h
sed -e '/#include "raster.h"/d' -e '/^static void f4/,/^  float s=n.y/d' -e '/^static void out(/,$d' \
 -e 's/int l,int k){$/int l,int k){grp(5);/' -e 's/^static void wheel(\(.*\)){V p\[10\]/static void wheel(\1){grp(10);V p[10]/' -e 's/i<10;i++/i<8;i++/g' -e 's/\.6283f/.7854f/g' -e 's/(i+1)%10/(i+1)%8/g' -e 's/poly(p,10/poly(p,8/' -e 's/poly(q,10/poly(q,8/' cars.c > ../gen/cars_cap.h
