#!/bin/zsh
# EXP-0097: host-rendered Genesis pictures of guest frames on the air route,
# every sprite shown (--ppm-all-sprites).
# Usage: host_frame.sh FRAME...  ->  local/exp97/pic/host-FRAME.ppm
cd ${0:A:h}/../../..
e=local/exp97; o=$e/hostpic.tmp; mkdir -p $o $e/pic
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > $o/natives.txt
./invenv.sh python -m tools.m68k.aot_recomp $R $o/aot.c --max-insns 9000 --profile $P --timing transfer --natives $o/natives.txt > /dev/null
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/aot.c $o/points.c -o $o/host
for f in "$@"; do
  route=($(python3 -c "
import sys
left=int(sys.argv[1]); out=[]
for seg in open(sys.argv[2]).read().split():
    n,b=seg.split(':'); n=int(n)
    if left<=0: break
    out.append(f'{min(n,left)}:{b}'); left-=n
print(' '.join(out))" $f research/experiments/EXP-0068/route-all-air.txt))
  $o/host --natives sor2 --timing transfer --hold-life --ppm-every $f --ppm-all-sprites ntsc-u $R $o/run-$f $route > $o/log-$f 2>&1
  cp $o/run-$f/frame-$(printf %06d $f).ppm $e/pic/host-$f.ppm && echo "host-$f"
done
rm -rf $o
