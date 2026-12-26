#!/bin/sh
# The M2.2b gate's Stage 1 pictures: for each tick in
# tools/decomp/sor2_m22b.py's STAGE1_PICTURE_TICKS, a slice build of the
# two-player route held at that tick (SOR2_STOP_TICK, SOR2_HOLD_LIFE=1) and
# tools/saturn/sor2_slice_picture.sh with HOLD_LIFE=1, so both sides hold
# both players' life.
#
# NOHOLD=1: the route without the held life instead: the ticks of
# NOHOLD_PICTURE_TICKS, builds of the route cut at NOHOLD_TICKS without
# SOR2_HOLD_LIFE, and pictures without HOLD_LIFE (the deaths, continues and
# game over the gate's deaths_game_over_to_title clause looks at).
#
# Usage: tools/saturn/sor2_stage1_pictures.sh OUT_DIR
#   AUDIO_DIR   default local/m22b-slice/audio
#   PAD_SCRIPT  default saturn/disc/gates/m22b_launch.pad
#
# Leaves OUT_DIR/host-T.ppm and OUT_DIR/saturn-T.ppm (the gate's PICTURES),
# the PNGs and diff-T.png where pixels differ; deletes each build and its
# run directory. Exit 1 when a run does not hold or a pixel differs.
# Builds read the live tree: do not edit it while this runs.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
cd "$repo_dir"
route=research/m2.2a-routes/2p-ab-brawl.txt
export SOR1_SLICE=0 SOR2_SLICE=1 SOR2_PACKS=1 SOR2_END_MARK=1 SLICE_TRACKS=${SLICE_TRACKS-"S2_00 S2_03 S2_0A S2_0B S2_12 S2_18"}
export AUDIO_DIR=${AUDIO_DIR:-"$repo_dir/local/m22b-slice/audio"}
export PAD_SCRIPT=${PAD_SCRIPT:-saturn/disc/gates/m22b_launch.pad}

if [ "${NOHOLD:-0}" = 1 ]; then
    ticks=$(./invenv.sh python -c "from tools.decomp.sor2_m22b import NOHOLD_PICTURE_TICKS as t; print(*t)")
    route_ticks=$(./invenv.sh python -c "from tools.decomp.sor2_m22b import NOHOLD_TICKS as t; print(t)")
    hold=
else
    ticks=$(./invenv.sh python -c "from tools.decomp.sor2_m22b import STAGE1_PICTURE_TICKS as t; print(*t)")
    route_ticks=16000
    hold=1
fi
status=0
for t in $ticks; do
    build=$(SOR2_ROUTE=$route SOR2_ROUTE_TICKS=$route_ticks SOR2_HOLD_LIFE=$hold SOR2_STOP_TICK=$t \
        saturn/disc/build_collection.sh "m22b-pic-$t" 2> "$out/build-$t.log" | tail -n 1)
    # Emulated seconds at most: the ticks at 60 a second, and 30 to spare;
    # the run ends as soon as the slice holds (SOR2_END_MARK).
    if ! HOLD_LIFE=$hold tools/saturn/sor2_slice_picture.sh "$build" "$route" "$t" "$out" $((t / 60 + 30)) \
        > "$out/picture-$t.log" 2>&1; then
        status=1
    fi
    tail -n 1 "$out/picture-$t.log"
    rm -rf "$build" "$out/run-$t"
done
rm -f "$out/run_mdrt"
exit "$status"
