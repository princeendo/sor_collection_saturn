#!/bin/sh
# Build the lifted-routine benchmark (M2.2b) with the pinned Yaul SDK.
#
# Usage: saturn/liftbench/build.sh CALLS.BIN EXPECT.BIN CORE_US.PAK
# CALLS.BIN comes from natbench_capture/natbench_pack
# (tools/host_ref/mdrt/natbench.sh), EXPECT.BIN from
# tools/host_ref/mdrt/liftbench_expect.c, CORE_US.PAK from
# tools/pack/pack_sor2.py. Prints a new folder under build/ holding
# saturn-liftbench.{cue,iso}, SHA256SUMS, the disassembly and the Satiator
# BIN/CUE under satiator/. The image holds cartridge-derived files: keep it
# out of version control.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

if [ "$#" -ne 3 ]; then
    printf 'Usage: %s CALLS.BIN EXPECT.BIN CORE_US.PAK\n' "$0" >&2
    exit 2
fi
abs() { printf '%s/%s\n' "$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)" "$(basename -- "$1")"; }
calls=$(abs "$1")
expect=$(abs "$2")
core=$(abs "$3")

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-liftbench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/bench,readonly" \
    --mount "type=bind,source=$repo_dir/src,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/natbench/natbench_format.h,target=/natbench_format.h,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$calls,target=/calls.bin,readonly" \
    --mount "type=bind,source=$expect,target=/expect.bin,readonly" \
    --mount "type=bind,source=$core,target=/core.pak,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 --env EXTRA_CFLAGS="${EXTRA_CFLAGS-}" \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /bench/Makefile /bench/main.c /bench/liftbench.h /natbench_format.h .
        cp /src/common/sor_game_mem.c /src/common/sor_game_mem.h /src/common/sat_pak.c \
            /src/common/sat_pak.h /src/common/sat_spak.c /src/common/sat_crc32.c /src/common/sat_crc32.h .
        cp /src/sor2/game/*.c /src/sor2/game/*.h .
        mkdir -p cd
        cp /calls.bin cd/CALLS.BIN
        cp /expect.bin cd/EXPECT.BIN
        cp /core.pak cd/CORE_US.PAK
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-liftbench.elf > saturn-liftbench.dis
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A build/saturn-liftbench.elf
        # No 68000 code may be linked (AGENTS.md).
        if "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm" build/saturn-liftbench.elf | grep -E " (m68k_|md_vdp|md_bus|mdrt_)" ; then
            echo "68000 runtime symbols linked" >&2
            exit 1
        fi
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d build/saturn-liftbench.elf | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"'
    '

cd "$output_dir"
shasum -a 256 saturn-liftbench.cue saturn-liftbench.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-liftbench.iso" "$output_dir/satiator"
