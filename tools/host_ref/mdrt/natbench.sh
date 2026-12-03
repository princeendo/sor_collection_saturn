#!/bin/sh
# Native routine benchmark (EXP-0044), host side. Needs the second game's
# cartridge. Builds the capture runner and the packer, finds the frame in
# FIRST..LAST whose calls to the five native entries run the most 68000
# instructions, captures every call to them in that frame and writes the
# Saturn program's calls file, OUT_DIR/CALLS.BIN, with the host checks
# (natbench_pack.c). With CHECK_AOT=1 it also replays the captures on the
# translator's output (exact timing, the five entries as the profile) with
# tools/host_ref/mdrt/replay_run.c, which must show no difference.
#
# Usage: tools/host_ref/mdrt/natbench.sh OUT_DIR [FIRST LAST]
# Environment: ROM, ROUTE (defaults: the second game and EXP-0042's
# 9,300-frame route); FRAME picks the frame instead of the busiest.
set -eu

if [ "$#" -ne 1 ] && [ "$#" -ne 3 ]; then
    printf 'Usage: %s OUT_DIR [FIRST LAST]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
mkdir -p "$1"
out_dir=$(CDPATH='' cd -- "$1" && pwd)
first=${2:-2400}
last=${3:-3000}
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
srcs="tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c"
native_srcs="tools/host_ref/sor2_lifted_seed/sor2/sor2_natives.c tools/host_ref/sor2_lifted_seed/sor2/sor2_020d0e.c tools/host_ref/sor2_lifted_seed/sor2/sor2_020df4.c"
native_srcs="$native_srcs tools/host_ref/sor2_lifted_seed/sor2/sor2_021dd8.c tools/host_ref/sor2_lifted_seed/sor2/sor2_021e98.c tools/host_ref/sor2_lifted_seed/sor2/sor2_021f6a.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt -Itools/host_ref/mdrt"

cd "$repo_dir"
# shellcheck disable=SC2086
clang $cflags -DMDRT_TRACE_HOOK tools/host_ref/mdrt/natbench_capture.c $srcs -o "$out_dir/natbench_capture"
# shellcheck disable=SC2086
clang $cflags -DREPLAY_NO_AOT -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -Itools/host_ref/sor2_lifted_seed -Isaturn/natbench \
    tools/host_ref/mdrt/natbench_pack.c tools/host_ref/mdrt/m68k.c $native_srcs -o "$out_dir/natbench_pack"

rm -rf "$out_dir/run"
if [ -z "${FRAME-}" ]; then
    # shellcheck disable=SC2086
    "$out_dir/natbench_capture" --stats "$first" "$last" "$out_dir/stats.txt" --no-ppm \
        ntsc-u "$rom" "$out_dir/run" $ROUTE > "$out_dir/stats-run.out"
    rm -rf "$out_dir/run"
    # The busiest frame; the earliest on a tie.
    FRAME=$(sort -k3,3nr -k1,1n "$out_dir/stats.txt" | head -1 | cut -d' ' -f1)
    awk -v f="$FRAME" '$1 == f { print "busiest frame " $1 ": " $2 " calls, " $3 " instructions in them" }
        { n++; c += $2; i += $3 } END { printf "frames %d: mean %.1f calls, %.1f instructions\n", n, c / n, i / n }' \
        "$out_dir/stats.txt"
fi
# shellcheck disable=SC2086
"$out_dir/natbench_capture" --frame "$FRAME" "$out_dir/captures.bin" --no-ppm \
    ntsc-u "$rom" "$out_dir/run" $ROUTE
rm -rf "$out_dir/run"
rc=0
"$out_dir/natbench_pack" "$rom" "$out_dir/captures.bin" "$out_dir/CALLS.BIN" > "$out_dir/pack.txt" || rc=$?
cat "$out_dir/pack.txt"
if [ "$rc" -ne 0 ]; then
    exit "$rc"
fi
shasum -a 256 "$out_dir/CALLS.BIN"

if [ "${CHECK_AOT:-0}" = 1 ]; then
    "$repo_dir/invenv.sh" python -m tools.host_ref.m68k.aot_recomp "$rom" "$out_dir/aot_exact.c" \
        --profile saturn/natbench/natbench_aot_profile.txt
    # shellcheck disable=SC2086
    clang $cflags tools/host_ref/mdrt/replay_run.c tools/host_ref/mdrt/m68k.c "$out_dir/aot_exact.c" -o "$out_dir/replay_run"
    "$out_dir/replay_run" "$rom" "$out_dir/captures.bin" aot
fi
