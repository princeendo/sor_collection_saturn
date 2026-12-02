#!/bin/zsh
# EXP-0097: per-frame VDP census (run_mdrt --vdp-census) on the three
# whole-game routes, with a host built as the preps' (natives, transfer
# timing, the translator profile).
cd ${0:A:h}/../../..
e=local/exp97; o=$e/census.tmp; mkdir -p $o
R=local/inputs/streets-of-rage-2-usa.md; P=saturn/port/sor2_aot_profile_natives.txt
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > $o/natives.txt
./invenv.sh python -m tools.m68k.aot_recomp $R $o/aot.c --max-insns 9000 --profile $P --timing transfer --natives $o/natives.txt > /dev/null
./invenv.sh python -m tools.m68k.test_points $R --profile $P > $o/points.c
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
  tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c \
  src/native/sor2/*.c $o/aot.c $o/points.c -o $o/host
for r in air brawl grapple; do
  $o/host --natives sor2 --timing transfer --no-ppm --hold-life --vdp-census $e/census-$r.csv ntsc-u $R $o/run-$r \
    $(cat research/experiments/EXP-0068/route-all-$r.txt) > $e/census-$r.log 2>&1 &
done
wait
for r in air brawl grapple; do echo "$r $(($(wc -l < $e/census-$r.csv) - 1)) frames"; done
rm -rf $o
