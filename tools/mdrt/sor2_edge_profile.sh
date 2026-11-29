#!/bin/sh
# Edge profile for the second game's translated code (EXP-0072).
#
# Translates the cartridge as saturn/port/build.sh does for a NATIVES=1
# transfer-timing image (9,000 instructions, the first 3,000 hot, the
# native-aware profile, no edge profile), marks every dynamic exit that
# leaves its region (--edge-profile), builds the host runner with
# MDRT_EDGE_PROFILE, plays EXP-0067's three whole-game routes (life held) and
# writes the summed counts, heaviest first, as lines 'SRC DST COUNT': the
# block a return or a jump through a register or table left, the PC it went
# to, and how often. The translator's --edges joins regions along them.
# Edges taken fewer than EDGE_MIN times (default 1000, the translator's
# --edge-min default) are left out.
#
# Needs the cartridge. Usage: tools/mdrt/sor2_edge_profile.sh OUT_FILE
# (normally saturn/port/sor2_aot_edges.txt). WORK_DIR (default a new folder
# under local/mdrt) keeps the build; it is deleted afterwards unless given.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_FILE\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
out_file=$1
cd "$repo_dir"
rom=local/inputs/streets-of-rage-2-usa.md
profile=saturn/port/sor2_aot_profile_natives.txt
if [ -n "${WORK_DIR-}" ]; then
    work=$WORK_DIR
    mkdir -p "$work"
    keep=1
else
    mkdir -p local/mdrt
    work=$(mktemp -d local/mdrt/edges.XXXXXX)
    keep=0
fi

./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > "$work/natives.txt"
./invenv.sh python -m tools.m68k.aot_recomp "$rom" "$work/aot_gen.c" --max-insns 9000 \
    --hot-insns 3000 --timing transfer --profile "$profile" --natives "$work/natives.txt" \
    --edge-profile > "$work/translate.txt"
./invenv.sh python -m tools.m68k.test_points "$rom" --profile "$profile" > "$work/test_points.c"
# shellcheck disable=SC2046
clang -std=c11 -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS -DMDRT_NATIVE_SOR2 \
    -DNAT_CHECK_ALIGN -DMDRT_EDGE_PROFILE tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c \
    src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c $(ls src/native/sor2/*.c) \
    "$work/aot_gen.c" "$work/test_points.c" -o "$work/host"

for r in brawl air grapple; do
    rm -rf "$work/run-$r"
    # shellcheck disable=SC2046
    MDRT_EDGES="$work/edges-$r.txt" "$work/host" --natives sor2 --timing transfer --no-ppm \
        --hold-life ntsc-u "$rom" "$work/run-$r" \
        $(cat "research/experiments/EXP-0068/route-all-$r.txt") > "$work/host-$r.out"
    rm -rf "$work/run-$r"
done

{
    echo "# Edge profile (EXP-0072, tools/mdrt/sor2_edge_profile.sh): dynamic exits that"
    echo "# leave their region, as 'SOURCE-BLOCK TARGET COUNT', summed over EXP-0067's"
    echo "# brawl, air and grapple whole-game routes (life held), heaviest first;"
    echo "# edges taken fewer than ${EDGE_MIN:-1000} times left out."
    cat "$work"/edges-*.txt | awk -v min="${EDGE_MIN:-1000}" \
        '{ n[$1 " " $2] += $3 } END { for (k in n) if (n[k] >= min) print k, n[k] }' |
        sort -k3,3nr -k1,1 -k2,2
} > "$out_file"
if [ "$keep" = 0 ]; then
    rm -rf "$work"
fi
printf '%s: %s edges\n' "$out_file" "$(grep -vc '^#' "$out_file")"
