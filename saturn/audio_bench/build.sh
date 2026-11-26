#!/bin/sh
# Build the Saturn audio cost benchmark (EXP-0028) with the pinned Yaul SDK.
#
# Usage: saturn/audio_bench/build.sh WINDOW.snd
# WINDOW.snd comes from tools/audio/sound_window.py. ymfm is read from
# local/vendor-src/ymfm (see docs/references.md for the pinned revision).
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
ymfm_dir="$repo_dir/local/vendor-src/ymfm/src"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
ymfm_rev=81aec25ccbb98f4873a255f7551ac4dadac59b4a

if [ "$#" -ne 1 ] || [ ! -f "$1" ]; then
    printf 'Usage: %s WINDOW.snd\n' "$0" >&2
    exit 2
fi
window=$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)/$(basename -- "$1")
if [ "$(git -C "$ymfm_dir/.." rev-parse HEAD 2>/dev/null)" != "$ymfm_rev" ]; then
    printf 'Expected ymfm %s in %s\n' "$ymfm_rev" "$ymfm_dir" >&2
    exit 2
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-audio-bench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/src/audio,target=/audio,readonly" \
    --mount "type=bind,source=$ymfm_dir,target=/ymfm,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$window,target=/window.snd,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp -R /src/Makefile /src/main.cpp /src/audio_core.h /src/audio_core.cpp /src/compat .
        cp /audio/sn76489.h /audio/sn76489.c .
        cp /ymfm/*.h /ymfm/*.ipp /ymfm/ymfm_opn.cpp /ymfm/ymfm_adpcm.cpp /ymfm/ymfm_ssg.cpp .
        mkdir -p cd
        cp /window.snd cd/SND.BIN
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d build/saturn-audio-bench.elf | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END { printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                  if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 } }'"'"'
    '

cd "$output_dir"
shasum -a 256 saturn-audio-bench.cue saturn-audio-bench.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-audio-bench.iso" "$output_dir/satiator"
