#!/bin/sh
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
mdrt_dir="$repo_dir/src/mdrt"
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
expected_sha="dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0"

allow_custom=0
profile_wram=0
program=saturn-sor1
case "${1-}" in
    --allow-custom-rom)
        allow_custom=1
        shift
        ;;
    --profile-wram)
        if [ "$#" -ne 2 ]; then
            printf 'Usage: %s --profile-wram path/to/synthetic-rom.gen\n' "$0" >&2
            exit 2
        fi
        allow_custom=1
        profile_wram=1
        program=saturn-wram-frame
        shift
        ;;
esac

rom_path=${1:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
if [ ! -f "$rom_path" ]; then
    printf 'Missing ROM file: %s\n' "$rom_path" >&2
    exit 2
fi
rom_abs=$(CDPATH='' cd -- "$(dirname -- "$rom_path")" && pwd)/$(basename -- "$rom_path")
rom_sha=$(shasum -a 256 "$rom_abs" | awk '{ print $1 }')
if [ "$allow_custom" -eq 0 ] && [ "$rom_sha" != "$expected_sha" ]; then
    printf 'Unexpected ROM SHA-256: %s (expected %s; pass --allow-custom-rom to override)\n' \
        "$rom_sha" "$expected_sha" >&2
    exit 2
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/$program.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

# The program image, including the cartridge payload, must fit in High WRAM.
aot_max_insns=${AOT_MAX_INSNS:-2600}
"$repo_dir/invenv.sh" python -m tools.m68k.aot_recomp \
    "$rom_abs" "$output_dir/aot_gen.c" --max-insns "$aot_max_insns"

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$mdrt_dir,target=/mdrt,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$rom_abs,target=/rom.bin,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    --env PROFILE_WRAM="$profile_wram" --env PROGRAM="$program" \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /src/saturn_video.h /src/saturn_video.c .
        if [ "$PROFILE_WRAM" = 1 ]; then
            cp /src/frame_timing.c .
        fi
        cp /mdrt/m68k.h /mdrt/m68k.c /mdrt/m68k_aot.h /mdrt/md_vdp.h /mdrt/md_vdp.c /mdrt/md_bus.h /mdrt/md_bus.c /mdrt/md_dac.h /mdrt/md_dac.c .
        cp /rom.bin ./rom.bin
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A "build/$PROGRAM.elf"
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-readelf" -l "build/$PROGRAM.elf"
        # Fail if any High WRAM section ends past 0x06100000 (the linker does not check).
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d "build/$PROGRAM.elf" | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x06100000)\n", max
                if (max > 101711872) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"' 
        rm -f ./rom.bin
    '

cd "$output_dir"
shasum -a 256 "$program.cue" "$program.iso" > SHA256SUMS
cat SHA256SUMS

cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/$program.iso" "$output_dir/satiator"
