#!/bin/zsh
# EXP-0081 build helper: build.sh LABEL ROUTE(s1|air|brawl|grapple) [paced|verify] [extra env...]
cd ${0:A:h}/../../..
e=local/slave-sh2
lab=$1 route=$2 kind=$3; shift 3
typeset -A P
P=(s1 local/exp66/prep-brawl brawl local/mdrt/exp68/prep-all-brawl air local/mdrt/exp71/prep-air grapple local/mdrt/exp68/prep-all-grapple)
p=$P[$route]
if [ $kind = verify ]; then k=(BENCH_VERIFY=1); else k=(BENCH_PACED=1); fi
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 $k "$@" \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$lab.log 2>&1 || { echo "build $lab failed"; tail -20 $e/build-$lab.log; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab.log | tail -1)
echo "$lab $d $(shasum -a 256 $d/satiator/*.bin 2>/dev/null | head -1 | cut -c1-16)"
