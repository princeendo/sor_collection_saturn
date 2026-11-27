#!/bin/sh
# Whole-route check for the second game's native routines (EXP-0043). Needs
# the cartridge. Build the interpreter runner twice from the working tree:
# plain, and with src/native/sor2 compiled in (-DMDRT_NATIVE_SOR2). Play the
# route with the plain build, with the native build without its natives
# (which must equal the plain run exactly) and with --natives sor2. Compare
# the work RAM after every frame (a hash per frame) and the checkpoint
# pictures (one PPM at the end of each route span), and print the first
# differing frame or that there is none.
#
# Work RAM is compared three ways: whole; live, with the dead stack read as
# zero (from STACK_FLOOR up to A7 at the end of the frame); and outside the
# stack area (below STACK_FLOOR). A native routine pushes no return address
# and cannot be interrupted, so the bytes below the stack pointer differ
# where an interrupt's stack frame landed (nothing reads them), and register
# copies an interrupt saves above it can hold a native routine's scratch
# registers. STACK_FLOOR (default FEC8) is the lowest stack address the
# interpreter used on EXP-0042's route (EXP-0043).
#
# A frame that differs outside the stack is listed with both runs' PC at the
# end of the frame. When the plain run is not in its wait loop (IDLE_PCS,
# default the second game's 001A4E 001A52) the frame ended with work in
# progress, and the runs, a few cycles apart, stopped it at different
# points; such a frame is "in progress", any other is a defect.
#
# Usage: tools/mdrt/native_parity.sh OUT_DIR
# Environment: ROM (default the second game's USA cartridge), ROUTE
# (default EXP-0042's 9,300-frame route), STACK_FLOOR and IDLE_PCS. Exit 0
# when the plain and off runs are identical, and the on run has the same
# pictures, the same work RAM outside the stack at the last frame, and no
# differing frame outside the stack that is not in progress.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out_dir=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
if [ -z "${ROUTE-}" ]; then
    block="200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B"
    block="$block 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R"
    ROUTE="300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S"
    i=0
    while [ "$i" -lt 12 ]; do
        ROUTE="$ROUTE $block"
        i=$((i + 1))
    done
fi
srcs="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
native_srcs="src/native/sor2/sor2_natives.c src/native/sor2/sor2_020d0e.c src/native/sor2/sor2_020df4.c"
native_srcs="$native_srcs src/native/sor2/sor2_021dd8.c src/native/sor2/sor2_021e98.c src/native/sor2/sor2_021f6a.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt"

cd "$repo_dir"
# shellcheck disable=SC2086
clang $cflags $srcs -o "$out_dir/interp"
# shellcheck disable=SC2086
clang $cflags -DMDRT_NATIVE_SOR2 $srcs $native_srcs -o "$out_dir/native"

play() { # NAME BINARY [OPTIONS...]
    name=$1
    bin=$2
    shift 2
    rm -rf "$out_dir/$name-run"
    # shellcheck disable=SC2086
    "$out_dir/$bin" "$@" --cpu-trace --wram-hash "$out_dir/$name.wram" \
        --stack-floor "${STACK_FLOOR:-FEC8}" ntsc-u "$rom" \
        "$out_dir/$name-run" $ROUTE > "$out_dir/$name.out" 2> "$out_dir/$name.cpu"
    printf '%s %s\n' "$name" "$(cat "$out_dir/$name.out")"
}
play interp interp
play off native
play on native --natives sor2

# First frame where column COL (2 whole, 3 live, 4 data) of two hash files differs.
first_diff() {
    paste -d' ' "$1" "$2" | awk -v c="$3" '$1 != $5 || $c != $(c + 4) { print $1; exit }'
}
# Frames where column COL differs.
count_diff() {
    paste -d' ' "$1" "$2" | awk -v c="$3" '$c != $(c + 4) { n++ } END { print n + 0 }'
}
# First checkpoint picture that differs, by name, or nothing.
first_ppm_diff() {
    for f in "$out_dir/$1-run"/frame-*.ppm; do
        g="$out_dir/$2-run/$(basename "$f")"
        if ! cmp -s "$f" "$g"; then
            basename "$f"
            return 0
        fi
    done
}

status=0
for pair in "interp off" "interp on"; do
    set -- $pair
    a="$out_dir/$1.wram"
    b="$out_dir/$2.wram"
    whole=$(first_diff "$a" "$b" 2)
    live=$(first_diff "$a" "$b" 3)
    data=$(first_diff "$a" "$b" 4)
    ppm=$(first_ppm_diff "$1" "$2")
    echo "$1 vs $2: first differing frame (frames differing):"
    echo "  work RAM whole       ${whole:-none} ($(count_diff "$a" "$b" 2))"
    echo "  live (dead stack 0)  ${live:-none} ($(count_diff "$a" "$b" 3))"
    echo "  outside the stack    ${data:-none} ($(count_diff "$a" "$b" 4))"
    echo "  checkpoint pictures  ${ppm:-none}"
    if [ "$2" = off ] && [ -n "$whole$ppm" ]; then status=1; fi
    if [ "$2" = on ] && [ -n "$ppm" ]; then status=1; fi
done

# Frames differing outside the stack: frame, PC at the end of the frame in
# each run, and whether the plain run was at its wait loop.
idle_pcs=${IDLE_PCS:-001A4E 001A52}
paste -d' ' "$out_dir/interp.wram" "$out_dir/on.wram" | awk '$4 != $8 { print $1 }' \
    > "$out_dir/differing.txt"
awk -v idle="$idle_pcs" '
    BEGIN { n = split(idle, list, " "); for (i = 1; i <= n; i++) is_idle[list[i]] = 1 }
    FILENAME == ARGV[1] { want[$1] = 1; next }
    FILENAME == ARGV[2] && ($2 in want) { pc_a[$2] = $3; next }
    FILENAME == ARGV[3] && ($2 in want) {
        state = ($2 in pc_a && !(pc_a[$2] in is_idle)) ? "in progress" : "DEFECT"
        printf "  frame %s: plain PC %s, native PC %s, %s\n", $2, pc_a[$2], $3, state
    }' "$out_dir/differing.txt" "$out_dir/interp.cpu" "$out_dir/on.cpu" > "$out_dir/differing-pc.txt"
cat "$out_dir/differing-pc.txt"
if grep -q DEFECT "$out_dir/differing-pc.txt"; then status=1; fi
if [ "$(tail -n 1 "$out_dir/interp.wram" | cut -d' ' -f4)" != \
     "$(tail -n 1 "$out_dir/on.wram" | cut -d' ' -f4)" ]; then
    echo "  the last frame differs outside the stack"
    status=1
fi
if [ "$status" -eq 0 ]; then
    echo "NATIVE PARITY OK"
fi
exit "$status"
