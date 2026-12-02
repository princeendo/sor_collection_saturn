#!/bin/zsh
# EXP-0096: interpreted instruction starts by PC (MDRT_STEP_HIST) over frames
# FROM..TO of the air route, host built as the prep's. Usage: step-hist.sh FROM TO
cd ${0:A:h}/../../..
e=local/exp96; o=$e/hist.tmp; mkdir -p $o; from=$1; to=$2
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > $o/natives.txt
./invenv.sh python -m tools.m68k.aot_recomp $R $o/aot.c --max-insns 9000 --profile $P --timing transfer --natives $o/natives.txt > /dev/null
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -DMDRT_PROFILE -DMDRT_STEP_HIST \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/aot.c $o/points.c -o $o/host
# the route cut after frame TO
route=($(python3 -c "
import sys
left=int(sys.argv[1]); out=[]
for seg in open(sys.argv[2]).read().split():
    n,b=seg.split(':'); n=int(n)
    if left<=0: break
    out.append(f'{min(n,left)}:{b}'); left-=n
print(' '.join(out))" $to research/experiments/EXP-0068/route-all-air.txt))
MDRT_STEP_HIST=$e/step-hist-$from-$to.txt MDRT_STEP_HIST_FROM=$from \
  $o/host --natives sor2 --timing transfer --no-ppm --hold-life ntsc-u $R $o/run $route > $e/step-hist.log 2>&1
echo "host exit $? $(wc -l < $e/step-hist-$from-$to.txt) pcs"
rm -rf $o
