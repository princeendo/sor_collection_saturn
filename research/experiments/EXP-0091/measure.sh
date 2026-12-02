#!/bin/zsh
# EXP-0091: build the air bench image (new path prep, 60-frame checks) from the live tree,
# run it, and print the DAC pacing counters. Usage: measure.sh LABEL
cd ${0:A:h}/../../..
lab=$1; e=local/exp91; p=local/exp88/prep-air
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$lab.log 2>&1 || { echo "build failed"; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab.log | tail -1)
echo "built $lab $d $(shasum -a 256 $d/satiator/*.bin | cut -c1-16)"
docker run --rm --platform=linux/amd64 --network=none -v "$PWD":/w -w /w \
  docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104 \
  /opt/tool-chains/sh2eb-elf/bin/sh2eb-elf-nm -n $d/build/saturn-sor2-bench.elf > $e/$lab.nm
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw $lab 2600 > $e/run-$lab.log 2>&1
s=$(ls $e/raw/$lab.*/mcs/*.mca | head -1)
echo "ran $lab $s"
./invenv.sh python research/experiments/EXP-0089/sound_counts.py $s $e/$lab.nm
