#!/bin/sh
# Build one image of the EXP-0035 console card, run it unattended in Mednafen
# in the default and full SH-2 cache modes, and keep the result.
#
# Usage: tools/saturn/build_card_image.sh NAME [VAR=VALUE ...]
#
# NAME is the image's folder name on the card (for example SOR1-T2). The
# VAR=VALUE words are extra build switches for saturn/port/build.sh
# (TIMING=transfer, PORT_SSHOFF=1, MDRT_PROFILE=1, BENCH_SAMPLE=1, ...).
# Every image is a paced combat route benchmark with work RAM checks
# (PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1) and is given
# IMAGE_NAME=NAME. CARD=0 in the environment leaves out BENCH_CARD=1.
#
# Outputs:
#   build/hardware-card-035/NAME/        the BIN and CUE, with SHA256SUMS
#   local/mdrt/exp35/card/NAME-default.png, NAME-full.png   final screens
#   local/mdrt/exp35/card/NAME.log       build log tail and section sizes
# The build folder and the run folders are deleted. Needs the cartridge at
# local/inputs/ and the quiet Mednafen profile. Several copies may run at
# once.
set -eu

if [ "$#" -lt 1 ]; then
    printf 'Usage: %s NAME [VAR=VALUE ...]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
name=$1
shift
card_dir="$repo_dir/build/hardware-card-035/$name"
out_dir="$repo_dir/local/mdrt/exp35/card"
raw_dir="$repo_dir/local/mdrt/exp35/raw"
mkdir -p "$out_dir"
log="$out_dir/$name.log"

card_switch="BENCH_CARD=1"
if [ "${CARD:-1}" = 0 ]; then
    card_switch="BENCH_CARD=0"
fi

cd "$repo_dir"
# shellcheck disable=SC2086
env PORT_BENCH=1 BENCH_PACED=1 BENCH_COMBAT=1 BENCH_CHECK=1 "$card_switch" \
    IMAGE_NAME="$name" "$@" saturn/port/build.sh > "$log.build" 2>&1 || {
    tail -5 "$log.build" >&2
    printf '%s: build failed for %s\n' "$0" "$name" >&2
    exit 1
}
build_dir=$(sed -n 's/^Build directory: //p' "$log.build" | head -1)
{
    printf 'image %s switches %s %s\n' "$name" "$card_switch" "$*"
    grep -E '^\.text|^\.rodata|^\.bss|High WRAM end|BIN SHA' "$log.build"
} > "$log"
rm -f "$log.build"

rm -rf "$card_dir"
mkdir -p "$card_dir"
cp "$build_dir"/satiator/*.bin "$build_dir"/satiator/*.cue "$card_dir/"
(cd "$card_dir" && shasum -a 256 ./*.bin ./*.cue > SHA256SUMS)

seconds=${RUN_SECONDS:-90}
(
    run=$(FAST=1 tools/saturn/run_bench.sh "$build_dir" "$raw_dir" "card-$name-default" "$seconds" 2>/dev/null)
    cp "$run/report.png" "$out_dir/$name-default.png"
    rm -rf "$run"
) &
(
    run=$(FAST=1 MEDNAFEN_ARGS='-ss.dbg_cem full' tools/saturn/run_bench.sh "$build_dir" "$raw_dir" "card-$name-full" "$seconds" 2>/dev/null)
    grep -q 'CPU Cache Emulation Mode: Full' "$run/mednafen.log"
    cp "$run/report.png" "$out_dir/$name-full.png"
    rm -rf "$run"
) &
wait
rm -rf "$build_dir"
[ -f "$out_dir/$name-default.png" ] && [ -f "$out_dir/$name-full.png" ]
printf '%s\n' "$card_dir"
