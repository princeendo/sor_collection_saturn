#!/bin/sh
# M4.2c: SoR3's three manifests, their check against every recorded route, and the lift
# queue.
#
# 1. For each edition a folder OUT_DIR/{us,jp,eu} with its manifest (callgraph.py).
# 2. Each route of research/m4.1c-routes/ once with sor3_trace.c: NAME.trace, NAME.targets
#    (its J lines, as pc_targets.c writes them) and the work RAM at the end, NAME.ram.
# 3. verify_coverage dynamic: no instruction ran outside the edition's manifest.
# 4. tools/decomp/sor3_m42.py: the triage and the queue.
#
# Usage: tools/decomp/sor3_m42.sh OUT_DIR
#   JOBS  routes that run at once, default 6: then about 10 minutes
# Writes OUT_DIR/{never-ran-triage,lift-queue}.tsv; copy them to research/m4.2-*.tsv.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
cd "$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)"
mkdir -p "$1/us" "$1/jp" "$1/eu"
OUT=$(CDPATH='' cd -- "$1" && pwd)
export OUT
D=tools/host_ref/mdrt

clang -std=c11 -Wall -Wextra -Werror -O2 -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -I"$D" \
    tools/decomp/sor3_trace.c "$D/m68k.c" "$D/md_bus.c" "$D/md_vdp.c" "$D/md_render.c" \
    "$D/md_dac.c" -o "$OUT/trace"
graph() { # EDITION ROM ENTRIES
    ./invenv.sh python -m tools.decomp.callgraph --game sor3 --extra "$3" \
        "local/inputs/$2.md" "$OUT/$1/sor3_manifest_$1.json" > "$OUT/$1/callgraph.out"
}
# Two routines jump to a set-up ($031518 / $0327CE) and a frame's work ($031A58 / $032D0E)
# of each of the eight stages, by JMP: far apart, 2,548 and 1,777 instructions as one
# routine. The sixteen are named as entries, so that each is a function of its own.
usa=348FA,35B62,3730C,38B28,3A5DA,3BE68,3F048,41CE8,34ED8,36284,379E2,39074,3AFF4,3CAD4,3F8E4,42764
graph us streets-of-rage-3-usa "$usa"
graph jp bare-knuckle-3-japan \
    35BD8,36E48,385F2,39E0E,3B8C0,3D11E,40298,42E44,361B6,3756A,38CC8,3A35A,3C2AA,3DD8A,40B34,43908
graph eu streets-of-rage-3-europe "$usa"

for f in research/m4.1c-routes/*.txt; do basename "$f" .txt; done |
    xargs -P "${JOBS:-6}" -n 1 sh -c '
        set -eu
        s=research/m4.1c-routes/$1.txt
        options=$(sed -n "s/^# options: //p" "$s")
        frames=$(sed -n "s/^# end: \([0-9]*\) frames.*/\1/p" "$s")
        case $1 in
            us-*) rom=streets-of-rage-3-usa WAIT=0011B8 ;;
            jp-*) rom=bare-knuckle-3-japan WAIT=002202 ;;
            eu-*) rom=streets-of-rage-3-europe WAIT=0011B8 ;;
        esac
        to=$OUT/${1%%-*}/$1
        export WAIT TRACE_OUT="$to.trace"
        # shellcheck disable=SC2086
        "$OUT/trace" --no-ppm --script "$s" ${options% *} --wram-final "$to.ram" \
            "${options##* }" "local/inputs/$rom.md" "$to.dir" > "$to.out" 2>&1 || exit 255
        rm -rf "$to.dir"
        grep -q "$frames frames.*faulted=0" "$to.out" || { echo "$1: another end"; exit 255; }
        sed -n "s/^J //p" "$to.trace" > "$to.targets"
        awk "/^I/ { print \$2, \$3 }" "$to.trace" > "$to.first"
        echo "$1: $frames frames, no fault"
    ' sh

for e in us jp eu; do
    ./invenv.sh python -m tools.decomp.verify_coverage dynamic \
        "$OUT/$e/sor3_manifest_$e.json" "$OUT/$e"/*.first
    rm "$OUT/$e"/*.first
done
rm "$OUT/trace"
./invenv.sh python -m tools.decomp.sor3_m42 "$OUT"
