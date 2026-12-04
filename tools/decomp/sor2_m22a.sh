#!/bin/sh
# M2.2a enumeration and parity harness for Streets of Rage 2 (USA): the gate's
# entry point (master plan §8).
#
# 1. Build the lag-free host reference (the original 68000 code, no natives,
#    with the trace hook for executed PCs and cartridge reads).
# 2. Replay every route on it (lag-free, exact timing): the five whole-game
#    bot routes (three one-player styles, two two-player teams), the M2.1a
#    Stage 1 routes for each character, and the Duel, continue/game-over and
#    options routes. Each writes the first tick of every executed instruction
#    (--pc-first), the cartridge read map (--rom-map) and the game mode, stage
#    and section per tick (--frame-extra).
# 3. Build the packs (tools/pack/pack_sor2.py) and run the checks
#    (tools/decomp/sor2_m22a.py): static manifest, dynamic cross-check, data
#    reads against CORE_US.PAK and g_core_pak, two-player object sections,
#    M2.2c batches, and the player 2 join parity check in both references.
#
# Usage: tools/decomp/sor2_m22a.sh OUT_DIR
#   ROM     default local/inputs/streets-of-rage-2-usa.md
#   ROUTES  default research/m2.2a-routes
#   WHOLE_GAME, M22A_ROUTES  development only: a subset of the routes (the
#           gate then fails its routes clause)
#
# Needs the cartridge (and Genesis Plus GX under local/retroarch for the
# parity check); writes only under OUT_DIR and build/.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
routes=${ROUTES:-"$repo_dir/research/m2.2a-routes"}
cd "$repo_dir"

want=4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1
have=$(shasum -a 256 "$rom" | cut -d ' ' -f 1)
if [ "$have" != "$want" ]; then
    printf '%s: SHA-256 %s, expected %s (SoR2 USA)\n' "$rom" "$have" "$want" >&2
    exit 1
fi

clang -std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt -DMDRT_TRACE_HOOK \
    tools/host_ref/mdrt/run_mdrt.c tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c \
    tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c \
    -o "$out/run_mdrt_ref"

run() { # NAME HOLD SCRIPT
    name=$1
    hold=$2
    rm -rf "$out/$name-run"
    # shellcheck disable=SC2086
    "$out/run_mdrt_ref" --no-ppm $hold --lag-free --timing exact \
        --pc-first "$out/$name.first" --rom-map "$out/$name" 1400 \
        --frame-extra "$out/$name.ctx" FC02,FC03,FC42,FC43,FC44,FC45 \
        --script "$3" ntsc-u "$rom" "$out/$name-run" > "$out/$name.out" 2> "$out/$name.err"
    rm -rf "$out/$name-run"
}

# Stage 1 with each character (tools/pack/sor2_census.sh's char0-3 routes).
block="200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B"
block="$block 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R"
for n in 0 1 2 3; do
    sel="100:-"
    k=0
    while [ "$k" -lt "$n" ]; do
        sel="$sel 6:R 20:-"
        k=$((k + 1))
    done
    sel="$sel $((100 - 26 * n)):-"
    {
        echo "300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S $sel 12:S 300:- 12:S"
        i=0
        while [ "$i" -lt 12 ]; do echo "$block"; i=$((i + 1)); done
    } > "$out/char$n.txt"
done

for r in ${WHOLE_GAME-1p-brawl 1p-air 1p-grapple 2p-ab-brawl 2p-ms-air}; do
    run "$r" --hold-life "$routes/$r.txt" &
done
for n in 0 1 2 3; do
    run "char$n" --hold-life "$out/char$n.txt" &
done
run duel "" "$routes/duel.txt" &
run continue-gameover "" "$routes/continue-gameover.txt" &
run options "" "$routes/options.txt" &
wait

shasum -a 256 "$rom" "$routes"/*.txt | sed "s#  $repo_dir/#  #" > "$out/inputs.sha256"
"$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$out/packs" --rom "$rom" --no-jp \
    --work "$out/pack-work" > "$out/pack.out"
"$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22a "$rom" "$out" \
    --command "tools/decomp/sor2_m22a.sh $1" ${M22A_ROUTES:+--routes "$M22A_ROUTES"}
