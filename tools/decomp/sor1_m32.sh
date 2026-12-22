#!/bin/sh
# M3.2a: SoR1's manifest, its check against every recorded route, and the
# lift queue.
#
# 1. The static manifest (tools/decomp/callgraph.py).
# 2. One replay of each route of research/m3.1b-routes/ but 2p-souther-fault
#    (it ends in the game's own crash): the first tick of each instruction, the
#    game mode and stage per tick, the indirect jump targets of the run, and the
#    code each stage fetches.
# 3. verify_coverage dynamic: no instruction ran outside the manifest.
# 4. tools/decomp/sor1_m32.py: the queue, callees first, in batches.
#
# Usage: tools/decomp/sor1_m32.sh OUT_DIR
#   ROM  default local/inputs/streets-of-rage-world.gen
# Writes OUT_DIR/lift_queue.tsv (copy it to research/m3.2-lift-queue.tsv).
# About 15 minutes: every instruction of every route passes through a pipe.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
cd "$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)"
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-local/inputs/streets-of-rage-world.gen}
. tools/decomp/sor1_routes.sh
m=tools/host_ref/mdrt

clang -std=c11 -Wall -Wextra -Werror -O2 -I$m -DMDRT_TRACE_HOOK $m/run_mdrt.c $m/m68k.c \
    $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c -o "$out/run_mdrt_ref"
clang -std=c11 -Wall -Wextra -Werror -O2 tools/decomp/pc_targets.c -o "$out/pc_targets"
./invenv.sh python -m tools.decomp.callgraph --game sor1 "$rom" "$out/sor1_manifest.json" > "$out/callgraph.out"

run() { # NAME
    rm -rf "${out:?}/$1-run"
    # shellcheck disable=SC2046
    { MDRT_TRACE_FILE=/dev/stdout MDRT_TRACE_FIRST=0 MDRT_TRACE_LAST=1000000 \
        "$out/run_mdrt_ref" --no-ppm $(sor1_hold "$1") --lag-free --timing exact \
        --pc-first "$out/$1.first" --rom-map "$out/$1" 0 --frame-extra "$out/$1.ctx" FF00,FF01,FF02,FF03,FF02,FF03 \
        --script "research/m3.1b-routes/$1.txt" "$(sor1_console "$1")" "$rom" "$out/$1-run" 2> "$out/$1.err" \
        && : > "$out/$1.ok"; } | "$out/pc_targets" "$rom" > "$out/$1.targets" || rm -f "$out/$1.ok"
    rm -f "$out/$1.events" "$out/$1.reader"
    rm -rf "${out:?}/$1-run"
}

rm -f "$out"/*.first "$out"/*.ctx "$out"/*.targets "$out"/*.map "$out"/*.ok
for r in $(sor1_routes); do
    run "$r" &
done
wait
for r in $(sor1_routes); do
    [ -f "$out/$r.ok" ] || { echo "route $r failed: see $out/$r.err" >&2; exit 1; }
done
rm -f "$out"/*.ok

./invenv.sh python -m tools.decomp.verify_coverage dynamic "$out/sor1_manifest.json" "$out"/*.first
./invenv.sh python -m tools.decomp.sor1_m32 "$out" "$out/lift_queue.tsv"
