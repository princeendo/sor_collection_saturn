#!/bin/sh
# Build the Satiator card probe (EXP-0035, Task 12b) with the pinned Yaul SDK.
#
# Usage: saturn/card_probe/build.sh
# Builds from the tracked source alone (no cartridge data). Prints a new
# folder under build/ holding saturn-card-probe.{cue,iso}, SHA256SUMS and the
# Satiator MODE1/2352 BIN/CUE under satiator/. The build ID written in the
# probe's file and shown on screen is the commit (git rev-parse --short=12
# HEAD), with "-dirty" when the probe's sources differ from it.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
program=saturn-card-probe

build_id=$(git -C "$repo_dir" rev-parse --short=12 HEAD)
if ! git -C "$repo_dir" diff --quiet HEAD -- saturn/card_probe saturn/card saturn/vendor/libsatiator; then
    build_id="$build_id-dirty"
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/$program.XXXXXX")
printf 'Build directory: %s\nBuild ID: %s\n' "$output_dir" "$build_id"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/card,target=/card,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/vendor/libsatiator,target=/libsat,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    --env PROBE_BUILD_ID="$build_id" --env PROGRAM="$program" \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c .
        mkdir -p card vendor/libsatiator
        cp /card/card_write.h /card/card_write.c /card/card_text.h /card/card_text.c /card/satiator_os.c card/
        cp /libsat/satiator.h /libsat/satiator.c vendor/libsatiator/
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A "build/$PROGRAM.elf"
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d "build/$PROGRAM.elf" | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"'
    '

cd "$output_dir"
shasum -a 256 "$program.cue" "$program.iso" > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/$program.iso" "$output_dir/satiator"
