#!/bin/zsh
cd ${0:A:h}/../../..
lab=${1:-nat-air}; e=local/exp88; p=local/mdrt/exp71/prep-air
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$lab.log 2>&1 || { echo build failed; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab.log | tail -1)
echo "built $d $(shasum -a 256 $d/satiator/*.bin | cut -c1-16)"
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw $lab 2600 > $e/run-$lab.log 2>&1
echo "ran $? $(ls $e/raw/$lab.*/mcs/*.mca | head -1)"
