#!/bin/sh
# M2.2c lift queue for Streets of Rage 2 (USA): every game routine a route
# runs, beyond the Stage 1 slice (master plan §M2.2c).
#
# 1. Build the lag-free host reference with the trace hook, pc_targets and
#    the static manifest (tools/decomp/callgraph.py).
# 2. Replay each route once, writing the first tick of each instruction
#    (--pc-first), the game mode and stage per tick (--frame-extra) and the
#    indirect jump targets (tools/decomp/pc_targets.c) of the whole run:
#    the M2.2a whole-game bot routes with the life held (2p-ab-brawl,
#    2p-ms-air, 1p-brawl, 1p-air, 1p-grapple), the Duel, continue/game-over
#    and options routes without it, the mid-game join script, and the
#    two-player route without --hold-life cut at the title
#    (sor2_m22b.py nohold-script); then the M2.2c-coverage hand routes
#    (waves 8-9): those named 1p-* or 2p-* with the life held, as
#    tests/parity/sor2_parity.sh replays them, the others without.
# 3. tools/decomp/sor2_m22c.py queue: the routines left to lift, callees
#    first, each with the route and tick parity should capture it from.
#
# Usage: tools/decomp/sor2_m22c.sh OUT_DIR
#   ROM  default local/inputs/streets-of-rage-2-usa.md
# Writes OUT_DIR/lift_queue.tsv (copy it to research/m2.2c-lift-queue.tsv).
# Needs the cartridge; writes only under OUT_DIR.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
routes="$repo_dir/research/m2.2a-routes"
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
clang -std=c11 -Wall -Wextra -Werror -O2 tools/decomp/pc_targets.c -o "$out/pc_targets"
"$repo_dir/invenv.sh" python -m tools.decomp.callgraph "$rom" "$out/sor2_manifest.json" > "$out/callgraph.out"
"$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22b nohold-script "$out/nohold.txt"

run() { # NAME HOLD SCRIPT
    name=$1
    hold=$2
    rm -rf "$out/$name-run"
    # shellcheck disable=SC2086
    MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=1000000 \
        "$out/run_mdrt_ref" --no-ppm $hold --lag-free --timing exact \
        --pc-first "$out/$name.first" --frame-extra "$out/$name.ctx" FC02,FC03,FC42,FC43,FC44,FC45 \
        --script "$3" ntsc-u "$rom" "$out/$name-run" 2> "$out/$name.err" \
        | "$out/pc_targets" "$rom" > "$out/$name.targets"
    rm -rf "$out/$name-run"
}

for r in 2p-ab-brawl 2p-ms-air 1p-brawl 1p-air 1p-grapple; do
    run "$r" --hold-life "$routes/$r.txt" &
done
run duel "" "$routes/duel.txt" &
run continue-gameover "" "$routes/continue-gameover.txt" &
run options "" "$routes/options.txt" &
run join "" tests/parity/scripts/sor2_p2_join.txt &
run nohold "" "$out/nohold.txt" &
for r in 1p-kind2c-jump-hold 1p-kind32-idle-vault 2p-stage2-walk-out; do
    run "$r" --hold-life "$routes/$r.txt" &
done
for r in attract-idle duel-stage-02 duel-stage-04 duel-stage-06 duel-stage-0c-p2-ko \
    duel-stage-0e duel-p2-ko duel-p2-ko-match forward-special-max forward-special-blaze \
    forward-special-skate; do
    run "$r" "" "$routes/$r.txt" &
done
wait

shasum -a 256 "$rom" "$routes"/*.txt tests/parity/scripts/sor2_p2_join.txt \
    | sed "s#  $repo_dir/#  #" > "$out/inputs.sha256"
"$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22c queue "$out" "$out/lift_queue.tsv"
