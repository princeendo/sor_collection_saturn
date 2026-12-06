#!/bin/sh
# M2.2b gate driver for Streets of Rage 2 (USA): the Stage 1 two-player slice
# (master plan §8).
#
# 1. Build the lag-free host reference with the trace hook, and the static
#    manifest (tools/decomp/callgraph.py).
# 2. Replay the two-player whole-game route (research/m2.2a-routes/
#    2p-ab-brawl.txt, Axel and Blaze) for the first tick of each instruction
#    and the game mode and stage per tick, then again over its Stage 1 ticks
#    for executed instructions per address (tools/decomp/pc_count.c); and
#    the mid-game join script (tests/parity/scripts/sor2_p2_join.txt) for
#    the first tick of each instruction, so the slice holds the join; the
#    route without --hold-life, cut at the title after its game over
#    (sor2_m22b.py nohold-script), for the same and its modes, so the slice
#    holds the deaths, continues, initials and best players screen; and all
#    three again for their indirect jump targets (tools/decomp/pc_targets.c).
# 3. tests/parity/sor2_native_run.sh: the host whole-game native run (the
#    reset, the main loop and every lifted routine against the lag-free
#    reference, tick by tick, on the route, the join script and the route
#    without the held life, with its
#    failure cases); then tests/parity/sor2_parity.sh: host parity of every
#    routine lifted into src/sor2/game/, with its mutants as the failure
#    case (the reset and the main loop take the native run's result). The
#    native run also writes native/join-2161.wram, its work RAM at the join
#    tick: Host-tier evidence that can be given as CANDIDATE by hand, never
#    taken as one here (a candidate is a Saturn run's).
# 4. tools/decomp/sor2_m22b.py gate: the slice's scope, where Stage 1's
#    per-tick work is, player 2's object at the join tick against the
#    reference (and the failure case: a reader of port 1 only), and each
#    gate clause. CANDIDATE, when set, is a Saturn run's 64 KiB work RAM at
#    the join tick of tests/parity/scripts/sor2_p2_join.txt. ROUTE_RUN, when
#    set, is a tools/saturn/sor2_slice_run.sh RUN_DIR of the two-player route
#    build (SOR2_ROUTE=research/m2.2a-routes/2p-ab-brawl.txt
#    SOR2_ROUTE_TICKS=16000 SOR2_HOLD_LIFE=1): its summary.txt gives the 60
#    fps and frame-timeline clauses. PICTURES, when set, is a
#    tools/saturn/sor2_stage1_pictures.sh OUT_DIR: the Stage 1 picture
#    clause. The route replay also logs when the reference reads its pads
#    (2p.pads, run_mdrt --pad-log): the timeline clause's Genesis side.
#
# Usage: tools/decomp/sor2_m22b.sh OUT_DIR
#   ROM        default local/inputs/streets-of-rage-2-usa.md
#   CANDIDATE  optional work RAM image (see 4)
#   ROUTE_RUN  optional Saturn route run directory (see 4)
#   PICTURES   optional Stage 1 picture directory (see 4)
#   NOHOLD_PICTURES  optional picture directory of the route without the
#              held life (NOHOLD=1 tools/saturn/sor2_stage1_pictures.sh)
#
# Needs the cartridge; writes only under OUT_DIR. Exit status 0 only when
# the gate passes.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
route="$repo_dir/research/m2.2a-routes/2p-ab-brawl.txt"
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
clang -std=c11 -Wall -Wextra -Werror -O2 tools/decomp/pc_count.c -o "$out/pc_count"
clang -std=c11 -Wall -Wextra -Werror -O2 tools/decomp/pc_targets.c -o "$out/pc_targets"
"$repo_dir/invenv.sh" python -m tools.decomp.callgraph "$rom" "$out/sor2_manifest.json" > "$out/callgraph.out"

rm -rf "$out/run-2p"
"$out/run_mdrt_ref" --no-ppm --hold-life --lag-free --timing exact \
    --pc-first "$out/2p.first" --frame-extra "$out/2p.ctx" FC02,FC03,FC42,FC43,FC44,FC45 \
    --pad-log "$out/2p.pads" --script "$route" ntsc-u "$rom" "$out/run-2p" > "$out/2p.out"
rm -rf "$out/run-2p"
rm -rf "$out/run-join"
"$out/run_mdrt_ref" --no-ppm --lag-free --timing exact \
    --pc-first "$out/join.first" --frame-extra "$out/join.ctx" FC02,FC03,FC42,FC43,FC44,FC45 \
    --script tests/parity/scripts/sor2_p2_join.txt ntsc-u "$rom" "$out/run-join" > "$out/join.out"
rm -rf "$out/run-join"
# The route without the held life, cut at NOHOLD_TICKS (the deaths, the
# continues, the initials, the best players screen and the title).
"$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22b nohold-script "$out/nohold.txt"
rm -rf "$out/run-nohold"
"$out/run_mdrt_ref" --no-ppm --lag-free --timing exact \
    --pc-first "$out/nohold.first" --frame-extra "$out/nohold.ctx" FC02,FC03,FC42,FC43,FC44,FC45 \
    --script "$out/nohold.txt" ntsc-u "$rom" "$out/run-nohold" > "$out/nohold.out"
rm -rf "$out/run-nohold"

# Stage 1: from the first in-game tick (mode $14) to the tick before Stage 2.
window=$("$repo_dir/invenv.sh" python -c "
from pathlib import Path
from tools.decomp.batches import read_ctx
from tools.decomp.sor2_m22b import stage1_window
a, b = stage1_window(read_ctx(Path('$out/2p.ctx')))
print(a, b - 1)")
first=${window% *}
last=${window#* }
rm -rf "$out/run-s1"
MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=$first MDRT_TRACE_LAST=$last \
    "$out/run_mdrt_ref" --no-ppm --hold-life --lag-free --timing exact \
    --script "$route" ntsc-u "$rom" "$out/run-s1" | "$out/pc_count" > "$out/stage1.counts"
rm -rf "$out/run-s1"
# Indirect jump targets from boot to Stage 1's end, and on the join
# script: a handler another routine's table reaches is a slice entry even
# when its code is a point inside other code (tools/decomp/pc_targets.c).
rm -rf "$out/run-t"
MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=$last \
    "$out/run_mdrt_ref" --no-ppm --hold-life --lag-free --timing exact \
    --script "$route" ntsc-u "$rom" "$out/run-t" | "$out/pc_targets" "$rom" > "$out/2p.targets"
rm -rf "$out/run-t"
MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=1000000 \
    "$out/run_mdrt_ref" --no-ppm --lag-free --timing exact \
    --script tests/parity/scripts/sor2_p2_join.txt ntsc-u "$rom" "$out/run-t" \
    | "$out/pc_targets" "$rom" > "$out/join.targets"
rm -rf "$out/run-t"
MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=1000000 \
    "$out/run_mdrt_ref" --no-ppm --lag-free --timing exact \
    --script "$out/nohold.txt" ntsc-u "$rom" "$out/run-t" | "$out/pc_targets" "$rom" > "$out/nohold.targets"
rm -rf "$out/run-t"

shasum -a 256 "$rom" "$route" tests/parity/scripts/sor2_p2_join.txt \
    tests/parity/scripts/sor2_p2_idle.txt ${CANDIDATE:+"$CANDIDATE"} \
    ${ROUTE_RUN:+"$ROUTE_RUN/summary.txt"} ${PICTURES:+"$PICTURES"/*.ppm} \
    ${NOHOLD_PICTURES:+"$NOHOLD_PICTURES"/*.ppm} \
    | sed "s#  $repo_dir/#  #" > "$out/inputs.sha256"
# SCOPE_ONLY=1 stops here: the inputs for `sor2_m22b.py scope` and
# `queue` are written, no parity and no gate report.
if [ "${SCOPE_ONLY:-0}" = 1 ]; then
    "$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22b queue "$out" "$out/lift_queue.tsv"
    exit 0
fi
# The whole-game native run, then parity of every lifted routine (both
# reports feed the parity clause).
ROM="$rom" tests/parity/sor2_native_run.sh "$out/native" > "$out/native.out" 2>&1 || true
ROM="$rom" NATIVE_RUN="$out/native/native_run.txt" tests/parity/sor2_parity.sh "$out/parity" \
    > "$out/parity.out" 2>&1 || true
"$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22b gate "$out" "$out" "$out/m22b.json" \
    --rom "$rom" ${CANDIDATE:+--candidate "$CANDIDATE"} ${ROUTE_RUN:+--route-run "$ROUTE_RUN"} \
    ${PICTURES:+--pictures "$PICTURES"} ${NOHOLD_PICTURES:+--nohold-pictures "$NOHOLD_PICTURES"} --parity "$out/parity/parity.txt" \
    --native-run "$out/native/native_run.txt" --command "tools/decomp/sor2_m22b.sh $1"
