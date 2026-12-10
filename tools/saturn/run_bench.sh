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
# KEEP_AUDIO=1 saves the recorded sound as audio.wav (AUDIO_RATE=44100,
# the SCSP's own rate, for tools/saturn/audio_gate.py; default the profile's). MEDNAFEN_ARGS adds its
# words to the emulator's command line, before the script's own options so
# that those win, for example "-ss.dbg_cem full" for full SH-2 cache
# emulation (EXP-0035). Words starting with
# -sound are refused: the run stays muted.
#
# FAST=1 runs with sound off and the speed throttle off (-sound 0
# -nothrottle 1), so the emulator runs as fast as the host allows. Emulated
# timing does not depend on host speed, so the report is the same. SECONDS
# is then EMULATED seconds: the script waits SECONDS / FAST_DIV wall seconds
# (FAST_DIV defaults to 2), prints the emulated seconds captured, and exits 3
# if the capture is shorter than SECONDS. FAST=1 cannot be used with
# KEEP_AUDIO=1.
#
# NO_CAPTURE=1 records no video or sound (EXP-0067): a capture of a
# whole-game route runs to about 13 GB. There is then no report.png and no
# check of the emulated seconds; use it with BENCH_FRAMES=1 images and
# MEDNAFEN_ARGS containing -autosave 1, whose save state (mcs/*.mca) holds
# the per-frame records (tools/saturn/frame_records.py).
#
# Host vsync and blit time sync are off: with them a hidden or covered
# window stalls the emulator on macOS. Emulated timing does not depend on
# either. Several instances may run at once (EXP-0035).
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
fast=${FAST:-0}
fast_div=${FAST_DIV:-2}
if [ "$fast" = 1 ] && [ "${KEEP_AUDIO-}" = 1 ]; then
    printf '%s: FAST=1 records no sound; do not combine it with KEEP_AUDIO=1\n' "$0" >&2
    exit 2
fi
if [ "$fast" = 1 ]; then
    sound_args="-sound 0 -nothrottle 1"
    wall_seconds=$(( (seconds + fast_div - 1) / fast_div ))
else
    sound_args="-sound 1 -sound.volume 0${AUDIO_RATE:+ -sound.rate $AUDIO_RATE}"
    wall_seconds=$seconds
fi
quiet_home="$repo_dir/local/mednafen/saturn-quiet"
cue=$(ls "$build_dir"/satiator/*.cue)
extra_args=${MEDNAFEN_ARGS-}
set -f # the words are not glob patterns
for word in $extra_args; do
    case "$word" in
        -sound* | --sound*)
            printf '%s: MEDNAFEN_ARGS may not set sound options (%s): runs stay muted\n' \
                "$0" "$word" >&2
            exit 2
            ;;
    esac
done
set +f
no_capture=${NO_CAPTURE:-0}
if [ "$no_capture" = 1 ] && { [ -n "${FRAME_TIMES-}" ] || [ "${KEEP_AUDIO-}" = 1 ]; }; then
    printf '%s: NO_CAPTURE=1 keeps no frames or sound; drop FRAME_TIMES and KEEP_AUDIO\n' "$0" >&2
    exit 2
fi
if [ "$no_capture" = 1 ]; then
    capture_args=
else
    capture_args="-qtrecord"
fi

(cd "$build_dir/satiator" && shasum -a 256 -c SHA256SUMS >/dev/null)
run=$(mktemp -d "$raw_dir/$label.XXXXXX")
cp "$quiet_home/mednafen.cfg" "$run/"
ln -s "$quiet_home/firmware" "$run/firmware"
set -f
# shellcheck disable=SC2086
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen \
    $extra_args \
    -force_module ss $sound_args \
    -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 \
    ${capture_args:+$capture_args "$run/capture.mov"} "$cue" > "$run/mednafen.log" 2>&1 &
emulator_pid=$!
set +f
sleep "$wall_seconds"
kill -INT "$emulator_pid"
wait "$emulator_pid" || true
if [ "$no_capture" = 1 ]; then
    printf 'ran %s wall seconds without a capture\n' "$wall_seconds" >&2
    printf '%s\n' "$run"
    exit 0
fi
captured=$(ffprobe -v error -show_entries format=duration -of csv=p=0 "$run/capture.mov")
printf 'captured %s emulated seconds in %s wall seconds\n' "$captured" "$wall_seconds" >&2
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
if [ "$fast" = 1 ] && [ "${captured%.*}" -lt "$seconds" ]; then
    printf '%s: captured %s emulated seconds, fewer than the %s asked for; lower FAST_DIV\n' \
        "$0" "$captured" "$seconds" >&2
    exit 3
fi
