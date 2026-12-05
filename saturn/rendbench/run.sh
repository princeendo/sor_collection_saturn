#!/bin/sh
# Run a renderer bench image (saturn/rendbench/build.sh) in muted Mednafen
# with full SH-2 cache emulation and no cartridge, then read its figures
# and compare its pictures with the host's (M2.2b).
#
# Usage: saturn/rendbench/run.sh BUILD_DIR REC_DIR OUT_DIR SECONDS NAME...
# NAMEs are the checkpoints in the image's order (host-NAME.ppm in
# REC_DIR). The quiet profile (docs/mednafen.md) is QUIET_HOME, default
# local/mednafen/saturn-quiet; a working copy of it is made under OUT_DIR
# and removed with the capture. Keeps OUT_DIR/results.txt,
# OUT_DIR/pictures.txt and the PNGs (saturn-NAME.png, diff-NAME.png).
set -eu

if [ "$#" -lt 5 ]; then
    printf 'Usage: %s BUILD_DIR REC_DIR OUT_DIR SECONDS NAME...\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir=$(CDPATH='' cd -- "$1" && pwd)
rec_dir=$(CDPATH='' cd -- "$2" && pwd)
mkdir -p "$3"
out=$(CDPATH='' cd -- "$3" && pwd)
seconds=$4
shift 4
quiet_home=${QUIET_HOME:-"$repo_dir/local/mednafen/saturn-quiet"}
cue=$(ls "$build_dir"/satiator/*.cue)
(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)

run="$out/run"
rm -rf "$run"
mkdir -p "$run/frames"
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
    -ss.cart none -ss.dbg_cem full -autosave 1 \
    -force_module ss -sound 1 -sound.volume 0 \
    -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 \
    -qtrecord "$run/capture.mov" "$cue" > "$run/mednafen.log" 2>&1 &
pid=$!
sleep "$seconds"
kill -INT "$pid"
wait "$pid" || true
grep -i "cache" "$run/mednafen.log" | head -n 2 || true
# Mednafen records the 320-dot picture as 10,560 x 480: 330 dots of 32
# units by 240 lines of 2 (EXP-0097). Every second frame is enough to find
# the black gaps.
ffmpeg -nostdin -loglevel error -i "$run/capture.mov" \
    -vf "select=not(mod(n\,2)),scale=330:240:flags=neighbor,crop=320:240:5:0" -fps_mode passthrough \
    -pix_fmt rgb24 "$run/frames/%05d.ppm"
rm -f "$run/capture.mov"
cd "$repo_dir"
./invenv.sh python -m tools.saturn.rendbench_result results "$(ls "$run"/mcs/*.mca | head -n 1)" | tee "$out/results.txt"
./invenv.sh python -m tools.saturn.rendbench_result pictures "$run/frames" "$rec_dir" "$out" "$@" | tee "$out/pictures.txt"
rm -rf "$run"
