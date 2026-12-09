#!/bin/sh
# INV-005 residency replay for Streets of Rage 2 (USA): replay the twelve
# M2.2a routes on the lag-free host reference (tools/decomp/sor2_m22a.sh's
# build and scripts), with the LZ/DMA events (--rom-map), the game mode,
# stage, section, both players' kinds and states and the play mode per tick (--frame-extra) and the
# CRAM colours not black per tick (--frame-lit); build the packs; then run
# tools/pack/sor2_residency.py over them.
#
# Usage: tools/pack/sor2_residency.sh OUT_DIR [JSON_OUT]
#   ROM     default local/inputs/streets-of-rage-2-usa.md
#   ROUTES  default research/m2.2a-routes
#
# Needs the cartridge; writes only under OUT_DIR (and JSON_OUT).
set -eu

if [ "$#" -lt 1 ]; then
    printf 'Usage: %s OUT_DIR [JSON_OUT]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
json=${2:-"$out/residency.json"}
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
        --rom-map "$out/$name" 1400 \
        --frame-extra "$out/$name.ctx" FC02,FC03,FC42,FC43,FC44,FC45,EF0C,EF0D,F00C,F00D,FC18,FC19,EF00,EF01,F000,F001 \
        --frame-lit "$out/$name.lit" \
        --script "$3" ntsc-u "$rom" "$out/$name-run" > "$out/$name.out" 2> "$out/$name.err"
    rm -rf "$out/$name-run" "$out/$name.map" "$out/$name.reader"
}

# Stage 1 with each character (as tools/decomp/sor2_m22a.sh).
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

for r in 1p-brawl 1p-air 1p-grapple 2p-ab-brawl 2p-ms-air; do
    run "$r" --hold-life "$routes/$r.txt" &
done
for n in 0 1 2 3; do
    run "char$n" --hold-life "$out/char$n.txt" &
done
run duel "" "$routes/duel.txt" &
run continue-gameover "" "$routes/continue-gameover.txt" &
run options "" "$routes/options.txt" &
# Not one of the twelve: M2.2a's mid-stage player 2 join (parity.py p2-join).
run p2-join "" tests/parity/scripts/sor2_p2_join.txt &
# Not one of the twelve either: the attract demo and Duel's other stage options
# (M2.2c-coverage routes).
for r in attract-idle duel-stage-02 duel-stage-04 duel-stage-06 duel-stage-08 duel-stage-0a \
    duel-stage-0c-p2-ko duel-stage-0e; do
    run "$r" "" "$routes/$r.txt" &
done
wait

shasum -a 256 "$rom" "$routes"/*.txt tests/parity/scripts/sor2_p2_join.txt tools/pack/sor2_layout.json | sed "s#  $repo_dir/#  #" > "$out/inputs.sha256"
"$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$out/packs" --rom "$rom" --no-jp \
    --work "$out/pack-work" > "$out/pack.out"
"$repo_dir/invenv.sh" python -m tools.pack.sor2_residency "$out" "$out/packs/SOR2" "$json" \
    --command "tools/pack/sor2_residency.sh $*"
