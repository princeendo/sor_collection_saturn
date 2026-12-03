#!/bin/zsh
# EXP-0100: 68000 instruction starts by PC outside natives, interpreter-only
# host (every instruction counted), over the frames listed in FRAMES_FILE of
# the air route. Usage: hist.sh FRAMES_FILE OUT
cd ${0:A:h}/../../..
e=local/exp100; o=$e/hist.tmp.$$; mkdir -p $o
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
# The transfer test points the prep's translated host uses: without them the
# interpreter's game drifts from the route the Saturn plays (EXP-0100).
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -DMDRT_STEP_HIST \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/points.c -o $o/host || exit 1
last=$(tail -1 $1)
route=($(python3 -c "
import sys
left=int(sys.argv[1]); out=[]
for seg in open(sys.argv[2]).read().split():
    n,b=seg.split(':'); n=int(n)
    if left<=0: break
    out.append(f'{min(n,left)}:{b}'); left-=n
print(' '.join(out))" $last research/experiments/EXP-0068/route-all-air.txt))
MDRT_STEP_HIST=$2 MDRT_STEP_HIST_FRAMES=$1 \
  $o/host --natives sor2 --timing transfer --no-ppm --hold-life ntsc-u $R $o/run $route > $o/log 2>&1
echo "host exit $? $(head -1 $o/log | cut -c1-120)"
rm -rf $o
