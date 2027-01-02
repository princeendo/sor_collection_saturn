#!/bin/sh
# Build the span bench (M4.2b) with the pinned Yaul SDK.
#
# Usage: saturn/spanbench/build.sh
# Makes the list of spans from tools/pack/sor3_layout.json, then prints a new
# folder under build/ holding saturn-spanbench.{cue,iso}, SHA256SUMS, spans.h,
# the disassembly in saturn-spanbench.dis and the Satiator MODE1/2352 BIN/CUE
# under satiator/. spans.h comes from a cartridge: never commit it.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-spanbench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"
cd "$repo_dir"
./invenv.sh python -m tools.saturn.spanbench list "$output_dir/spans.h"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/src/sor3/game,target=/game,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/hwcost,target=/hwcost,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/diagnostic,target=/diag,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1798675200 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /game/sor3_data.c /game/sor3_data.h /hwcost/rows.c /hwcost/rows.h .
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-spanbench.elf > saturn-spanbench.dis
    '

cd "$output_dir"
shasum -a 256 saturn-spanbench.cue saturn-spanbench.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
./invenv.sh python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-spanbench.iso" "$output_dir/satiator"
