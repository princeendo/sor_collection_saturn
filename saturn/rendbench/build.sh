#!/bin/sh
# Build the renderer bench (M2.2b) with the pinned Yaul SDK.
#
# Usage: saturn/rendbench/build.sh REC_DIR FRAME...
# REC_DIR holds port-<F>.bin recordings (run_mdrt -DMDRT_PORT_CHECK
# --port-record, saturn/rendbench/rendbench.h) of every FRAME and of
# FRAME - 1; a FRAME of the form jNNNN names port-jNNNN.bin (the join
# script's). Checkpoint k is C<k>A.BIN (F - 1) and C<k>B.BIN (F) on the
# disc, in the order given. EXTRA_CFLAGS reaches the compiler (for
# example -DSOR2_RND_MUTANT=1). Prints a new folder under build/ holding
# saturn-rendbench.{cue,iso}, SHA256SUMS, the disassembly and the
# Satiator BIN/CUE under satiator/. The image holds cartridge-derived
# files: keep it out of version control.
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

if [ "$#" -lt 2 ]; then
    printf 'Usage: %s REC_DIR FRAME...\n' "$0" >&2
    exit 2
fi
rec=$(CDPATH='' cd -- "$1" && pwd)
shift

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/saturn-rendbench.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"
mkdir -p "$output_dir/cdin"
k=0
for f in "$@"; do
    case $f in
        j*) n=${f#j}; prev="j$((n - 1))" ;;
        *) prev=$((f - 1)) ;;
    esac
    c=$(printf '%X' "$k")
    cp "$rec/port-$prev.bin" "$output_dir/cdin/C${c}A.BIN"
    cp "$rec/port-$f.bin" "$output_dir/cdin/C${c}B.BIN"
    k=$((k + 1))
done

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/bench,readonly" \
    --mount "type=bind,source=$repo_dir/src,target=/src,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 --env EXTRA_CFLAGS="${EXTRA_CFLAGS-}" \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    "$sdk_image" /bin/sh -ec '
        cp /bench/Makefile /bench/main.c /bench/rendbench.h /bench/rendbench_replay.h .
        cp /src/common/sat_video.c /src/common/sat_video.h /src/common/sat_hw.c /src/common/sat_hw.h /src/common/sat_cd.c /src/common/sat_cd.h \
            /src/common/sat_pak.c /src/common/sat_pak_table.c /src/common/sat_pak.h .
        cp /src/sor2/render/sor2_vdp_port.c /src/sor2/render/sor2_vdp_port.h \
            /src/sor2/render/sor2_draw.c /src/sor2/render/sor2_draw.h \
            /src/sor2/render/sor2_rnd.c /src/sor2/render/sor2_rnd.h .
        mkdir -p cd
        cp cdin/*.BIN cd/
        make build NOCOLOR=1
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-objdump" -d build/saturn-rendbench.elf > saturn-rendbench.dis
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm" -n build/saturn-rendbench.elf > saturn-rendbench.sym
        # No 68000 code and no Genesis VDP may be linked (AGENTS.md).
        if "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm" build/saturn-rendbench.elf | grep -E " _?(m68k_|md_vdp|md_bus|md_render|mdrt_)" ; then
            echo "68000 runtime or Genesis VDP symbols linked" >&2
            exit 1
        fi
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d build/saturn-rendbench.elf | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"'
    '
rm -rf "$output_dir/cdin"

cd "$output_dir"
shasum -a 256 saturn-rendbench.cue saturn-rendbench.iso > SHA256SUMS
cat SHA256SUMS
cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/saturn-rendbench.iso" "$output_dir/satiator"
