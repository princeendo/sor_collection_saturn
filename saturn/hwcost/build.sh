#!/bin/sh
# Build the hardware cost image (EXP-0035) with the pinned Yaul SDK.
#
# Usage: [HWCOST_SLAVE_MODES=1|2|3] saturn/hwcost/build.sh
# HWCOST_SLAVE_MODES=1 runs every row with the slave SH-2 idle, sleeping
# and stopped (EXP-0073); 2 builds HW-DUAL from dual.c (EXP-0082): the
# slave idle, working and stopped, its own costs and the handoff cost;
# 3 builds HW-BSC from bsc.c (EXP-0084): both CPUs' bus state controller
# registers, and the master's rows with the slave's refresh off and with
# the slave in software standby.
# The default image is EXP-0035's.
# Builds from the tracked source alone. Prints a new folder under build/
# holding saturn-hwcost.{cue,iso}, SHA256SUMS, the disassembly in
# saturn-hwcost.dis and the Satiator MODE1/2352 BIN/CUE under satiator/.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-hwcost.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env HWCOST_SLAVE_MODES="${HWCOST_SLAVE_MODES:-0}" \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /src/dual.c /src/bsc.c /src/rows.c /src/rows.h .
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-hwcost.elf > saturn-hwcost.dis
    '

cd "$output_dir"
shasum -a 256 saturn-hwcost.cue saturn-hwcost.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-hwcost.iso" "$output_dir/satiator"
