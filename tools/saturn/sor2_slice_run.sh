#!/bin/sh
# Run a slice SOR2.BIN image (build_collection.sh SOR2_SLICE=1 with
# SOR2_ROUTE) unattended and collect its probe (M2.2b).
#
# Usage: tools/saturn/sor2_slice_run.sh BUILD_DIR RUN_DIR [SECONDS]
#
# Boots the image in a working copy of the quiet profile (RUN_DIR, made
# fresh) with full SH-2 cache emulation, no cartridge, sound off and the
# throttle off (a timing run: emulated timing does not depend on either),
# no capture, and -autosave 1, for SECONDS emulated seconds (default 90;
# FAST_DIV 2 wall seconds each, as run_bench.sh). Mednafen saves a state on
# exit; from it this writes
#   RUN_DIR/summary.txt   the probe and the frame log's statistics
#   RUN_DIR/frames.csv    the frame log (the last 2,048 frames)
#   RUN_DIR/heavy.csv     the first 64 heavy frames from frame 1,770: late,
#                         lost, or busy from 75% (probe version 6)
#   RUN_DIR/wram.bin      the work RAM at the stop tick, if the image has
#                         SOR2_STOP_TICK and reached it (the CANDIDATE of
#                         tools/decomp/sor2_m22b.sh)
# and keeps the state (RUN_DIR/mcs/*.mca) for a resumed capture.
set -eu

if [ "$#" -lt 2 ]; then
    printf 'Usage: %s BUILD_DIR RUN_DIR [SECONDS]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir=$(CDPATH='' cd -- "$1" && pwd)
rm -rf "$2"
mkdir -p "$2"
run=$(CDPATH='' cd -- "$2" && pwd)
seconds=${3:-90}
fast_div=${FAST_DIV:-2}
quiet_home=${QUIET_HOME:-"$repo_dir/local/mednafen/saturn-quiet"}
cue=$(ls "$build_dir"/satiator/*.cue)
(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen -ss.dbg_cem full -ss.cart none -autosave 1 \
    -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 "$cue" > "$run/mednafen.log" 2>&1 &
pid=$!
sleep $(( (seconds + fast_div - 1) / fast_div ))
kill -INT "$pid"
wait "$pid" || true
grep -q "CPU Cache Emulation Mode: Full" "$run/mednafen.log"
state=$(ls "$run"/mcs/*.mca)
cd "$repo_dir"
./invenv.sh python -m tools.saturn.sor2_slice_probe summary "$state" > "$run/summary.txt"
./invenv.sh python -m tools.saturn.sor2_slice_probe frames "$state" > "$run/frames.csv"
./invenv.sh python -m tools.saturn.sor2_slice_probe frames --heavy "$state" > "$run/heavy.csv"
./invenv.sh python -m tools.saturn.sor2_slice_probe wram "$state" "$run/wram.bin" > /dev/null 2>&1 ||
    rm -f "$run/wram.bin"
cat "$run/summary.txt"
