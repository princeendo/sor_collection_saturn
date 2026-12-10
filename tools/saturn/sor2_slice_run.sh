#!/bin/sh
# Run a slice SOR2.BIN image (build_collection.sh SOR2_SLICE=1 with
# SOR2_ROUTE) unattended and collect its probe (M2.2b).
#
# Usage: tools/saturn/sor2_slice_run.sh BUILD_DIR RUN_DIR [SECONDS]
#
# Boots the image in a working copy of the quiet profile (RUN_DIR, made
# fresh) with full SH-2 cache emulation, no cartridge unless SS_CART=extram4, sound off and the
# throttle off (a timing run: emulated timing does not depend on either),
# no capture, and -autosave 1, for at most SECONDS emulated seconds
# (default 90; FAST_DIV 2 wall seconds each, as run_bench.sh). A build made
# with SOR2_END_MARK=1 marks its backup RAM when it holds at SOR2_STOP_TICK
# or halts; Mednafen saves backup RAM to sav/*.bkr about 3 emulated seconds
# after a write, so the run ends as soon as that file shows the mark
# (RUN_DIR/end.txt: the mark and the wall seconds). Without the mark it
# waits the whole bound. CACHE=default drops -ss.dbg_cem full (Mednafen's
# default cache mode): for functional runs only, never for timing figures.
# SEED_BKR=FILE starts the run from that 32 KiB internal Backup RAM image
# (sav/ named as exec_gate's, -filesys.fname_sav %f.%x).
# Mednafen saves a state on exit; from it this writes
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
case ${CACHE:-full} in
full) cem="-ss.dbg_cem full" cem_log="CPU Cache Emulation Mode: Full" ;;
default) cem='' cem_log='' ;;
*) echo "CACHE must be full or default" >&2; exit 2 ;;
esac
cue=$(ls "$build_dir"/satiator/*.cue)
(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
mkdir -p "$run/sav"
[ -z "${SEED_BKR:-}" ] || cp "$SEED_BKR" "$run/sav/$(basename "$cue" .cue).bkr"
start=$(date +%s)
# shellcheck disable=SC2086
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen $cem -ss.cart "${SS_CART:-none}" -autosave 1 \
    -filesys.fname_sav %f.%x -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 "$cue" > "$run/mednafen.log" 2>&1 &
pid=$!
# The end mark (sor2_sat_main.c, SOR2_END_MARK): "SOR2END", a reason
# (H: held at the stop tick, S: stopped) and the frame, big-endian, in the
# last 16 bytes of the 32 KiB backup RAM image.
mark=
limit=$((start + (seconds + fast_div - 1) / fast_div))
while [ "$(date +%s)" -lt "$limit" ] && kill -0 "$pid" 2>/dev/null; do
    for bkr in "$run"/sav/*.bkr; do
        if [ -f "$bkr" ] && [ "$(tail -c 16 "$bkr" | head -c 7)" = SOR2END ]; then
            mark=$(tail -c 9 "$bkr" | od -An -tu1 | awk 'NR == 1 {printf "%c at frame %d", $1, (($2*256+$3)*256+$4)*256+$5}')
        fi
    done
    [ -z "$mark" ] || break
    sleep 0.5
done
kill -INT "$pid"
wait "$pid" || true
printf '%s after %s wall s (bound %s)\n' "${mark:-no end mark}" "$(($(date +%s) - start))" \
    "$(((seconds + fast_div - 1) / fast_div))" > "$run/end.txt"
[ -z "$cem_log" ] || grep -q "$cem_log" "$run/mednafen.log"
state=$(ls "$run"/mcs/*.mca)
cd "$repo_dir"
./invenv.sh python -m tools.saturn.sor2_slice_probe summary "$state" > "$run/summary.txt"
./invenv.sh python -m tools.saturn.sor2_slice_probe frames "$state" > "$run/frames.csv"
./invenv.sh python -m tools.saturn.sor2_slice_probe frames --heavy "$state" > "$run/heavy.csv"
./invenv.sh python -m tools.saturn.sor2_slice_probe wram "$state" "$run/wram.bin" > /dev/null 2>&1 ||
    rm -f "$run/wram.bin"
cat "$run/summary.txt"
