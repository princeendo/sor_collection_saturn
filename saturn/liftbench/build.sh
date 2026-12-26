#!/bin/sh
# Build the lifted-routine benchmark (M2.2b) with the pinned Yaul SDK.
#
# Usage: saturn/liftbench/build.sh LIFT.BIN CORE_US.PAK [DRAW.BIN]
# LIFT.BIN comes from tools/host_ref/mdrt/liftbench_pack.c, CORE_US.PAK
# from tools/pack/pack_sor2.py, the optional DRAW.BIN (the renderer subset's
# tables) from tools/host_ref/mdrt/drawbench_capture.c. Prints a new folder under build/ holding
# saturn-liftbench.{cue,iso}, SHA256SUMS, the disassembly and the Satiator
# BIN/CUE under satiator/. The image holds cartridge-derived files: keep it
# out of version control.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

if [ "$#" -ne 2 ] && [ "$#" -ne 3 ]; then
    printf 'Usage: %s LIFT.BIN CORE_US.PAK [DRAW.BIN]\n' "$0" >&2
    exit 2
fi
abs() { printf '%s/%s\n' "$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)" "$(basename -- "$1")"; }
lift=$(abs "$1")
core=$(abs "$2")
draw=
if [ "$#" -eq 3 ]; then draw=$(abs "$3"); fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-liftbench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/bench,readonly" \
    --mount "type=bind,source=$repo_dir/src,target=/src,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$lift,target=/lift.bin,readonly" \
    --mount "type=bind,source=$core,target=/core.pak,readonly" \
    ${draw:+--mount} ${draw:+"type=bind,source=$draw,target=/draw.bin,readonly"} \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 --env EXTRA_CFLAGS="${EXTRA_CFLAGS-}" \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /bench/Makefile /bench/main.c /bench/liftbench.h .
        cp /src/common/sor_game_mem.c /src/common/sor_game_mem.h /src/common/sat_hw.c /src/common/sat_hw.h /src/common/sat_cd.c /src/common/sat_cd.h \
            /src/common/sat_pak.c /src/common/sat_pak_table.c \
            /src/common/sat_pak.h /src/common/sat_spak.c /src/common/sat_crc32.c /src/common/sat_crc32.h .
        cp /src/sor2/game/*.c /src/sor2/game/*.h /src/sor2/render/*.c /src/sor2/render/*.h .
        mkdir -p cd
        cp /lift.bin cd/LIFT.BIN
        cp /core.pak cd/CORE_US.PAK
        if [ -f /draw.bin ]; then cp /draw.bin cd/DRAW.BIN; fi
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-liftbench.elf > saturn-liftbench.dis
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A build/saturn-liftbench.elf
        # No 68000 code may be linked (AGENTS.md).
        if "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm" build/saturn-liftbench.elf | grep -E " _?(m68k_|md_vdp|md_bus|mdrt_)" ; then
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
