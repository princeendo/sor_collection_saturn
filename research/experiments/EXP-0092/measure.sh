#!/bin/zsh
# EXP-0092: host prep for the current natives (checks every 60 frames), the
# stage areas of its path, then the air bench image built and run on it.
# Usage: measure.sh LABEL
cd ${0:A:h}/../../..
lab=$1; e=local/exp92; p=$e/prep-$lab
rm -rf $p
./invenv.sh python -m tools.saturn.sor2_route_prep research/experiments/EXP-0068/route-all-air.txt $p \
  --every 60 --ends 23820,36360,56820,81060,108960,125040,151440,174180 > $e/prep-$lab.log 2>&1 || { echo prep failed; exit 1; }
echo "prep $lab host digest $(cat $p/host.digest)"
# Stage areas: a host like the prep's, its work RAM trace read for $FFFC42/$FFFC44.
o=$e/stages-$lab.tmp; mkdir -p $o; R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > $o/natives.txt
./invenv.sh python -m tools.m68k.aot_recomp $R $o/aot.c --max-insns 9000 --profile $P --timing transfer --natives $o/natives.txt > /dev/null
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -DMDRT_PROFILE \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/aot.c $o/points.c -o $o/host
mkfifo $o/fifo
./invenv.sh python research/experiments/EXP-0092/stages.py $o/fifo $e/stages-$lab.txt &
$o/host --natives sor2 --timing transfer --no-ppm --hold-life --wram-trace $o/fifo ntsc-u $R $o/run \
  $(cat research/experiments/EXP-0068/route-all-air.txt) > /dev/null
wait; rm -rf $o
echo "stages $lab $(wc -l < $e/stages-$lab.txt) areas"
env GAME=sor2 PORT_BENCH=1 BENCH_CHECK=1 BENCH_FRAMES=1 TIMING=transfer NATIVES=1 BENCH_PACED=1 PORT_SSHOFF=1 \
  BENCH_ROUTE_INC=$p/route.inc BENCH_CHECK_INC=$p/check.inc saturn/port/build.sh > $e/build-$lab.log 2>&1 || { echo build failed; exit 1; }
d=$(grep -o "build/saturn-sor2-bench\.[A-Za-z0-9]*" $e/build-$lab.log | tail -1)
echo "built $lab $d $(shasum -a 256 $d/satiator/*.bin | cut -c1-16)"
NO_CAPTURE=1 FAST=1 FAST_DIV=2 MEDNAFEN_ARGS='-ss.cart extram4 -ss.dbg_cem full -autosave 1' \
  tools/saturn/run_bench.sh $d $e/raw $lab 2600 > $e/run-$lab.log 2>&1
echo "ran $lab $(ls $e/raw/$lab.*/mcs/*.mca | head -1)"
rm -rf $d
