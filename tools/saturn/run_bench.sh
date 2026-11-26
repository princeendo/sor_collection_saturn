#!/bin/sh
# Run a port image (saturn-sor1-bench or saturn-sor1) unattended in muted
# Mednafen and keep its last frame and backup RAM (EXP-0025).
#
# Usage: tools/saturn/run_bench.sh BUILD_DIR RAW_DIR LABEL [SECONDS]
#
# Creates RAW_DIR/LABEL.XXXXXX as a working copy of the quiet profile, boots
# the CUE in BUILD_DIR/satiator for SECONDS (default 90), then writes
# report.png (the last captured frame) and, for BENCH_DUMP=1 builds, leaves
# the per-frame dump in sav/*.bkr for tools/saturn/bench_dump.py. FRAME_TIMES
# ("20 35.5") also saves frame-<seconds>.png at those capture times, and
# KEEP_AUDIO=1 saves the recorded sound as audio.wav. MEDNAFEN_ARGS adds its
# words to the emulator's command line, for example "-ss.dbg_cem full" for
# full SH-2 cache emulation (EXP-0035), which needs a longer run (200 s).
# Host vsync and blit time sync are off: with them a hidden or covered
# window stalls the emulator on macOS. Emulated timing does not depend on
# either. Run one instance at a time.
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
extra_args=${MEDNAFEN_ARGS-}

(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)
run=$(mktemp -d "$raw_dir/$label.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
# shellcheck disable=SC2086
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
    -force_module ss -sound 1 -sound.volume 0 \
    -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 \
    $extra_args \
    -qtrecord "$run/capture.mov" "$cue" > "$run/mednafen.log" 2>&1 &
emulator_pid=$!
sleep "$seconds"
kill -INT "$emulator_pid"
wait "$emulator_pid" || true
ffmpeg -nostdin -loglevel error -sseof -1 -i "$run/capture.mov" -frames:v 1 \
    -vf 'scale=704:480:flags=neighbor,setsar=1' "$run/report.png"
for t in ${FRAME_TIMES-}; do
    ffmpeg -nostdin -loglevel error -ss "$t" -i "$run/capture.mov" -frames:v 1 \
        -vf 'scale=704:480:flags=neighbor,setsar=1' "$run/frame-$t.png"
done
if [ "${KEEP_AUDIO-}" = 1 ]; then
    # The emulator's own audio output, as 16-bit stereo WAV (EXP-0029).
    ffmpeg -nostdin -loglevel error -i "$run/capture.mov" -vn -c:a pcm_s16le "$run/audio.wav"
fi
rm -f "$run/capture.mov"
printf '%s\n' "$run"
