#!/bin/zsh
# EXP-0098: the air route unpaced with BENCH_VERIFY (every frame's video
# output digested), for RENDER=emulated or native; prints VSEQ.
# Usage: verify.sh RENDER
cd ${0:A:h}/../../..
r=$1; e=local/exp98; p=local/exp93/prep-runners
mkdir -p $e
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 BENCH_VERIFY=1 TIMING=transfer NATIVES=1 PORT_SSHOFF=1 RENDER=$r \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-verify-$r.log 2>&1 || { echo "build failed"; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-verify-$r.log | tail -1)
echo "built verify-$r $d $(shasum -a 256 $d/satiator/*.bin | cut -c1-16)"
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw verify-$r 4000 > $e/run-verify-$r.log 2>&1
m=$(ls $e/raw/verify-$r.*/mcs/*.mca | head -1)
echo "ran verify-$r $(./invenv.sh python -m tools.saturn.frame_records summary $m --top 0 | head -1)"
echo "VSEQ $r $(./invenv.sh python -m tools.saturn.bench_vseq $m 174180 100CB2FD)"
rm -rf $d
