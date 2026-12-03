#!/bin/zsh
# EXP-0100: sampled, only frames over SPIKE ticks, (with debug info) air image over FROM..TO (new path, checks from local/exp93/prep-runners).
# Usage: sample.sh LABEL FROM TO SECONDS
cd ${0:A:h}/../../..
e=local/exp100; p=local/exp93/prep-runners; lab=$1
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
  BENCH_SAMPLE=1 DEBUG_INFO=1 BENCH_SAMPLE_FROM=$2 BENCH_SAMPLE_TO=$3 BENCH_SAMPLE_SPIKE=${SPIKE:-} \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$lab.log 2>&1 || { echo "build failed"; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab.log | tail -1)
echo "built $lab $d"
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw $lab $4 > $e/run-$lab.log 2>&1
echo "ran $lab $? $(ls $e/raw/$lab.*/mcs/*.mca | head -1)"
