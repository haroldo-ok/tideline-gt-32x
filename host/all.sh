#!/bin/sh
# full desktop test: sanitizers, 8 routes, controller-only run, lowest detail
cd "$(dirname "$0")/.."; make -B -C host SAN="-fsanitize=address,undefined -fno-sanitize=shift" >/tmp/hostbuild.log 2>&1 || { grep error /tmp/hostbuild.log|head; exit 1; }
grep warning /tmp/hostbuild.log; r=0
for t in host/route?.txt host/controller.txt; do host/run $t >/tmp/o 2>/tmp/e || { r=1; cat /tmp/o; head -5 /tmp/e; }; tail -1 /tmp/o; done
sed 's/^every 3/every 7\ndetail 3/' host/route3.txt > /tmp/d3.txt; host/run /tmp/d3.txt >/tmp/o || r=1; tail -1 /tmp/o; exit $r
