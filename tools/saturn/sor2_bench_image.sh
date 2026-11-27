#!/bin/sh
# Build one route benchmark image of the second game (EXP-0048) and run it
# unattended in Mednafen with the 4 MiB extended RAM cartridge, in the
# default and full SH-2 cache modes, keeping the final screens.
#
# Usage: tools/saturn/sor2_bench_image.sh NAME [VAR=VALUE ...]
#
# The VAR=VALUE words are extra build switches for saturn/port/build.sh
# (TIMING=transfer, PORT_SSHOFF=1, NATIVES=1, MDRT_PROFILE=1, ...). Every
# image is GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1. RUN_SECONDS
# (default 360) is the emulated time each run is given.
#
# Outputs:
#   local/mdrt/exp48/NAME-default.png, NAME-full.png   final screens
#   local/mdrt/exp48/NAME.log   switches, section sizes, High WRAM end,
#                               BIN SHA-256 and the emulator's cart and cache lines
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
out_dir="$repo_dir/local/mdrt/exp48"
raw_dir="$repo_dir/local/mdrt/exp48/raw"
mkdir -p "$out_dir"
log="$out_dir/$name.log"

cd "$repo_dir"
# shellcheck disable=SC2086
env GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 "$@" \
    saturn/port/build.sh > "$log.build" 2>&1 || {
    tail -20 "$log.build" >&2
    printf '%s: build failed for %s\n' "$0" "$name" >&2
    exit 1
}
build_dir=$(sed -n 's/^Build directory: //p' "$log.build" | head -1)
{
    printf 'image %s switches GAME=sor2 PORT_BENCH=1 BENCH_PACED=1 BENCH_CHECK=1 %s\n' "$name" "$*"
    grep -E '^AOT generated|^\.text|^\.rodata|^\.data|^\.bss|High WRAM end' "$log.build"
    (cd "$build_dir/satiator" && shasum -a 256 ./*.bin ./*.cue)
} > "$log"
rm -f "$log.build"

seconds=${RUN_SECONDS:-360}
for mode in default full; do
    (
        args='-ss.cart extram4'
        if [ "$mode" = full ]; then
            args="$args -ss.dbg_cem full"
        fi
        run=$(FAST=1 MEDNAFEN_ARGS="$args" tools/saturn/run_bench.sh "$build_dir" "$raw_dir" \
            "$name-$mode" "$seconds" 2>"$out_dir/$name-$mode.err") || true
        if [ -n "$run" ] && [ -f "$run/report.png" ]; then
            cp "$run/report.png" "$out_dir/$name-$mode.png"
            grep -i -E 'cart|Cache Emulation' "$run/mednafen.log" > "$out_dir/$name-$mode.mednafen" || true
            rm -rf "$run"
        fi
    ) &
done
wait
rm -rf "$build_dir"
cat "$out_dir/$name-default.err" "$out_dir/$name-full.err" >> "$log"
rm -f "$out_dir/$name-default.err" "$out_dir/$name-full.err"
[ -f "$out_dir/$name-default.png" ] && [ -f "$out_dir/$name-full.png" ]
