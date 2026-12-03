#!/bin/sh
# Build the native routine benchmark (EXP-0044) with the pinned Yaul SDK.
#
# Usage: saturn/natbench/build.sh CALLS.BIN [ROM]
# CALLS.BIN comes from tools/host_ref/mdrt/natbench.sh; ROM (default: the second
# game's USA cartridge in local/inputs) feeds the translator (transfer
# timing, as the port's best image) and the transfer-timing test points,
# with natbench_aot_profile.txt (the five native entries). Prints a new
# folder under build/ holding saturn-natbench.{cue,iso}, SHA256SUMS, the
# disassembly in saturn-natbench.dis and the Satiator MODE1/2352 BIN/CUE
# under satiator/. The image holds CALLS.BIN, which is derived from the
# cartridge: keep it out of version control.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
expected_sha="4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1"

if [ "$#" -lt 1 ] || [ "$#" -gt 2 ]; then
    printf 'Usage: %s CALLS.BIN [ROM]\n' "$0" >&2
    exit 2
fi
calls=$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)/$(basename -- "$1")
rom=${2:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
rom_sha=$(shasum -a 256 "$rom" | awk '{ print $1 }')
if [ "$rom_sha" != "$expected_sha" ]; then
    printf 'Unexpected ROM SHA-256: %s (expected %s)\n' "$rom_sha" "$expected_sha" >&2
    exit 2
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-natbench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

profile="$source_dir/natbench_aot_profile.txt"
"$repo_dir/invenv.sh" python -m tools.host_ref.m68k.aot_recomp "$rom" "$output_dir/aot_gen.c" \
    --profile "$profile" --timing transfer
"$repo_dir/invenv.sh" python -m tools.host_ref.m68k.test_points "$rom" --profile "$profile" \
    > "$output_dir/test_points.c"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$repo_dir/tools/host_ref/mdrt,target=/mdrt,readonly" \
    --mount "type=bind,source=$repo_dir/tools/host_ref/sor2_lifted_seed,target=/native,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$calls,target=/calls.bin,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /src/natbench_format.h /src/natbench_lean.h /src/natbench_check.h .
        cp /mdrt/m68k.h /mdrt/m68k.c /mdrt/m68k_aot.h /mdrt/mdrt_profile.h .
        mkdir -p native/sor2
        cp /native/native.h native/
        cp /native/sor2/*.h /native/sor2/*.c native/sor2/
        # One wrapper per native source for each variant (natbench_*.h).
        for f in 020d0e 020df4 021dd8 021e98 021f6a natives; do
            printf "#include \"natbench_lean.h\"\n#include \"native/sor2/sor2_%s.c\"\n" \
                "$f" > "lean_$f.c"
            printf "#include \"natbench_check.h\"\n#include \"native/sor2/sor2_%s.c\"\n" \
                "$f" > "chk_$f.c"
        done
        mkdir -p cd
        cp /calls.bin cd/CALLS.BIN
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-natbench.elf > saturn-natbench.dis
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A build/saturn-natbench.elf
        # As saturn/port/build.sh: High WRAM must end 32 KiB below its top.
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d build/saturn-natbench.elf | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"'
    '

cd "$output_dir"
shasum -a 256 saturn-natbench.cue saturn-natbench.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-natbench.iso" "$output_dir/satiator"
