#!/bin/sh
# EXP-0070: how many distinct 68000 instructions cover each share of the
# instructions the second and third games execute in steady gameplay (attract
# demos after each demo's first 300 frames, and scripted play after its
# first 300 gameplay frames), wait loops left out. Each run streams an
# MDRT_TRACE_HOOK instruction trace through a pipe into pc_count.
#
# Usage: coverage.sh OUT      (INPUTS: folder of the cartridges, default local/inputs)
set -eu
if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
inputs=$(CDPATH='' cd -- "${INPUTS:-$repo_dir/local/inputs}" && pwd)
cd "$repo_dir"
rom2=$inputs/streets-of-rage-2-usa.md
rom3=$inputs/streets-of-rage-3-usa.md
sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_TRACE_HOOK $sources -o "$out/run_trace"
clang -std=c11 -Wall -Wextra -Werror -O2 "$here/pc_count.c" -o "$out/pc_count"
wait2="-001A4E -001A52 -001A6C -001A70"
wait3="-0011C0 -0011C4"
trace() { # NAME LAST_FRAME "PC_COUNT ARGS" RUN_MDRT ARGS...
    name=$1 last=$2 count_args=$3
    shift 3
    rm -f "$out/$name.fifo"
    mkfifo "$out/$name.fifo"
    # shellcheck disable=SC2086
    "$out/pc_count" $count_args < "$out/$name.fifo" > "$out/$name.cov" &
    MDRT_TRACE_FILE="$out/$name.fifo" MDRT_TRACE_FIRST=1 MDRT_TRACE_LAST="$last" \
        "$out/run_trace" --no-ppm --timing transfer "$@" > "$out/$name.out" 2>&1 || true
    wait
    rm -f "$out/$name.fifo"
    rm -rf "$out/$name.run"
}
# Steady ranges from analyze.py's segments (measure.sh runs, transfer timing).
trace a3 36311 "4152-5148 10390-11368 16593-17593 22820-23824 29060-30066 35302-36311 $wait3" \
    ntsc-u "$rom3" "$out/a3.run" 36311:- &
trace a2 15055 "5666-7265 13456-15055 $wait2" ntsc-u "$rom2" "$out/a2.run" 15055:- &
# shellcheck disable=SC2046
trace p3 12201 "2502-12201 $wait3" --hold-byte DF6C 52 ntsc-u "$rom3" "$out/p3.run" \
    $(cat "$here/play-sor3.txt") &
# shellcheck disable=SC2046
trace p2 11624 "1925-11624 $wait2" --hold-life ntsc-u "$rom2" "$out/p2.run" \
    $(cat "$here/play-sor2.txt") &
wait
for name in a2 a3 p2 p3; do
    printf '== %s: %s\n' "$name" "$(head -c 120 "$out/$name.out")"
    cat "$out/$name.cov"
done
