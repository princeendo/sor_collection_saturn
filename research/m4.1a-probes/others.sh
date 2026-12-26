#!/bin/sh
# SoR1 and SoR2 in run_mdrt: commit $1 (before the SoR3 change) against the working tree.
# Run from the repository root with OUT exported (a new, empty folder) and the cartridges in local/inputs;
# prints one line for each run.
set -eu
D=tools/host_ref/mdrt
mkdir "$OUT/old" "$OUT/new"
git archive "$1" $D | tar -x -C "$OUT/old"
mkdir -p "$OUT/new/tools/host_ref"
cp -R $D "$OUT/new/tools/host_ref/"
for v in old new; do
    S=$OUT/$v/$D
    clang -std=c11 -O2 -I"$S" -DMDRT_TRACE_HOOK "$S/run_mdrt.c" "$S/m68k.c" \
        "$S/md_bus.c" "$S/md_vdp.c" "$S/md_render.c" "$S/md_dac.c" -o "$OUT/$v/run"
done
compare() {
    script=$1 region=$2 rom=$3
    shift 3
    same=1
    for v in old new; do
        (cd "$OUT/$v" && rm -rf r w v h log && ./run --script "$R/research/$script" --no-ppm \
            --lag-free --timing exact --wram-final w --vdp-final v --frame-hash h "$@" \
            "$region" "$R/local/inputs/$rom" r >log 2>&1) || echo "$v: exit $?"
    done
    for f in w v h log; do
        cmp "$OUT/old/$f" "$OUT/new/$f" || same=0
    done
    echo "$script $* same=$same frames=$(wc -l <"$OUT/new/h" | tr -d ' ')"
}
R=$PWD
S1=streets-of-rage-world.gen
S2=streets-of-rage-2-usa.md
compare m2.2a-routes/2p-ab-brawl.txt ntsc-u $S2 --hold-life
compare m2.2a-routes/1p-air.txt ntsc-u $S2
compare m2.2a-routes/1p-brawl.txt ntsc-u $S2 --start-stage 5
compare m2.2a-routes/attract-idle.txt ntsc-j streets-of-rage-2-japan-europe.md
compare m3.1b-routes/1p-axel.txt ntsc-u $S1 --hold-life
compare m3.1b-routes/2p-blaze.txt ntsc-u $S1 --hold-life
compare m3.1b-routes/1p-adam.txt ntsc-u $S1 --start-stage 4
