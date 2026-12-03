#!/bin/zsh
# EXP-0099: the host's VDP state after guest frame FRAME of the air route
# (run_mdrt --vdp-final), decoded by state_at.py; with SATURN.ppm also the
# bounding box of the pixels that differ from the host picture.
# Usage: state_at.sh FRAME [SATURN.ppm]
cd ${0:A:h}/../../..
f=$1; e=local/exp99; o=$e/state-$f.tmp; mkdir -p $o
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > $o/natives.txt
./invenv.sh python -m tools.m68k.aot_recomp $R $o/aot.c --max-insns 9000 --profile $P --timing transfer --natives $o/natives.txt > /dev/null
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/aot.c $o/points.c -o $o/host
route=($(python3 -c "
import sys
left=int(sys.argv[1]); out=[]
for seg in open(sys.argv[2]).read().split():
    n,b=seg.split(':'); n=int(n)
    if left<=0: break
    out.append(f'{min(n,left)}:{b}'); left-=n
print(' '.join(out))" $f ${ROUTE:-research/experiments/EXP-0068/route-all-air.txt}))
$o/host --natives sor2 --timing transfer --hold-life --ppm-every $f --ppm-all-sprites --vdp-final $e/vdp-$f.bin \
  ntsc-u $R $o/run-$f $route > $o/log-$f 2>&1
cp $o/run-$f/frame-$(printf %06d $f).ppm $e/host-$f.ppm
./invenv.sh python research/experiments/EXP-0099/state_at.py $e/vdp-$f.bin $e/host-$f.ppm ${2:-}
rm -rf $o
