#!/bin/sh
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

diagnostic=${1:-boot}
case "$diagnostic" in
    boot) program=saturn-diagnostic ;;
    subsystems) program=saturn-subsystems ;;
    wram) program=saturn-wram ;;
    pcm-stream) program=saturn-pcm-stream ;;
    *) printf 'Usage: %s [boot|subsystems|wram|pcm-stream]\n' "$0" >&2; exit 2 ;;
esac

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/$program.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/tools/host_ref/mdrt,target=/mdrt,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/src/xorriso-fixed-dates.sh \
    --env DIAGNOSTIC="$diagnostic" \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /src/subsystems.c .
        if [ "$DIAGNOSTIC" = wram ]; then
            cp /src/wram.c /mdrt/m68k.h /mdrt/m68k_aot.h /mdrt/mdrt_profile.h .
        elif [ "$DIAGNOSTIC" = pcm-stream ]; then
            cp /src/pcm_stream.c .
        fi
        make build NOCOLOR=1
    '

cd "$output_dir"
shasum -a 256 "$program.cue" "$program.iso" > SHA256SUMS
cat SHA256SUMS
