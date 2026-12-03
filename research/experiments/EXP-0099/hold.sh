#!/bin/zsh
# EXP-0099: an unpaced BENCH_VERIFY image held at frame FRAME (RENDER as
# given); keeps the build folder's symbols and the run's state.
# Usage: hold.sh RENDER FRAME  ->  local/exp99/hold-RENDER-FRAME/{state.mca,image.sym}
cd ${0:A:h}/../../..
r=$1; f=$2; e=local/exp99; p=local/exp93/prep-runners; o=$e/hold-$r-$f
mkdir -p $o
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 BENCH_VERIFY=1 TIMING=transfer NATIVES=1 PORT_SSHOFF=1 RENDER=$r \
  BENCH_STOP_FRAME=$f BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $o/build.log 2>&1 || { echo "build failed"; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $o/build.log | tail -1)
cp $d/build/saturn-sor2-bench.sym $o/image.sym
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw hold-$r-$f $(( f * 100 / 5992 + 90 )) > $o/run.log 2>&1
cp $(ls $e/raw/hold-$r-$f.*/mcs/*.mca | head -1) $o/state.mca
rm -rf $d $e/raw/hold-$r-$f.*
echo "held $r $f"
