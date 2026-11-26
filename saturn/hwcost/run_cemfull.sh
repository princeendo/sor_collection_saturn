#!/bin/sh
# Run an image like tools/saturn/run_bench.sh, but with Mednafen's full
# SH-2 cache emulation (-ss.dbg_cem full, EXP-0039). The shared script
# takes no extra emulator options, so this copy adds the one option.
#
# Usage: saturn/hwcost/run_cemfull.sh BUILD_DIR RAW_DIR LABEL [SECONDS]
#
# Same outputs as run_bench.sh: RAW_DIR/LABEL.XXXXXX with report.png, the
# frame-<seconds>.png captures named in FRAME_TIMES, and mednafen.log, which
# must show "CPU Cache Emulation Mode: Full". Sound is recorded muted.
set -eu

if [ "$#" -lt 3 ]; then
    printf 'Usage: %s BUILD_DIR RAW_DIR LABEL [SECONDS]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir=$(CDPATH='' cd -- "$1" && pwd)
mkdir -p "$2"
raw_dir=$(CDPATH='' cd -- "$2" && pwd)
label=$3
seconds=${4:-90}
quiet_home="$repo_dir/local/mednafen/saturn-quiet"
cue=$(ls "$build_dir"/satiator/*.cue)

(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)
run=$(mktemp -d "$raw_dir/$label.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
    -force_module ss -sound 1 -sound.volume 0 \
    -ss.region_autodetect 0 -ss.region_default na \
    -ss.dbg_cem full \
    -video.glvsync 0 -video.blit_timesync 0 \
    -qtrecord "$run/capture.mov" "$cue" > "$run/mednafen.log" 2>&1 &
emulator_pid=$!
sleep "$seconds"
kill -INT "$emulator_pid"
wait "$emulator_pid" || true
grep -q 'CPU Cache Emulation Mode: Full' "$run/mednafen.log" || {
    printf 'Full cache emulation was not selected; see %s\n' "$run/mednafen.log" >&2
    exit 1
}
ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
    -vf 'scale=704:480:flags=neighbor,setsar=1' "$run/report.png"
for t in ${FRAME_TIMES-}; do
    ffmpeg -nostdin -loglevel error -ss "$t" -i "$run/capture.mov" -frames:v 1 \
        -vf 'scale=704:480:flags=neighbor,setsar=1' "$run/frame-$t.png"
done
rm -f "$run/capture.mov"
printf '%s\n' "$run"
