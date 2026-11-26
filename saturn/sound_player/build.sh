#!/bin/sh
# Build the YM2612-to-SCSP sound player (EXP-0029) with the pinned Yaul SDK.
#
# Usage: saturn/sound_player/build.sh WINDOW.snd
# WINDOW.snd comes from tools/audio/sound_window.py.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
    printf 'Usage: %s WINDOW.snd\n' "$0" >&2
    exit 2
fi
window=$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)/$(basename -- "$1")

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-sound-player.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/src/audio,target=/audio,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$window,target=/window.snd,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /audio/ym_scsp.h /audio/ym_scsp.c /audio/scsp_seq68k.inc .
        mkdir -p cd
        cp /window.snd cd/SND.BIN
        make build NOCOLOR=1
    '

cd "$output_dir"
shasum -a 256 saturn-sound-player.cue saturn-sound-player.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-sound-player.iso" "$output_dir/satiator"
