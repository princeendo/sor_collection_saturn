#!/bin/zsh
# EXP-0088: sampled air images, one per slow stretch; builds in turn, runs in parallel.
cd ${0:A:h}/../../..
e=local/exp88; p=local/mdrt/exp71/prep-air
for w in 102000:106000 54000:56000 132000:134000 110000:112000; do
  f=${w%:*} t=${w#*:}
  env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
    BENCH_SAMPLE=1 BENCH_SAMPLE_FROM=$f BENCH_SAMPLE_TO=$t \
    BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$f.log 2>&1 || { echo "build $f failed"; continue; }
  d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$f.log | tail -1)
  echo "built $f $d"
  ( NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
      tools/saturn/run_bench.sh $d $e/raw s$f 2600 > $e/run-$f.log 2>&1; echo "ran $f $?" ) &
done
wait
echo all done
