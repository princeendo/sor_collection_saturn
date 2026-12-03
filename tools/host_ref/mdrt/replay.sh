#!/bin/sh
# Function replay harness (EXP-0036, EXP-0043). Needs the cartridge. Build
# the capture runner and the replay tool, capture entries to the routine at
# ADDR (hex) on a route, and replay them against each candidate.
#
# Usage: tools/host_ref/mdrt/replay.sh ADDR OUT_DIR
#
# Environment:
#   ROM         cartridge (default: the first game's World cartridge)
#   ROUTE       route spans (default: the 2,580-frame USA route of
#               route_parity.sh --combat)
#   CANDIDATES  candidates to replay (default "aot fault"):
#                 aot     translated code; must show no difference
#                 fault   aot with a flipped work RAM byte; must differ
#                 native  the second game's native routine for ADDR
#                         (tools/host_ref/sor2_lifted_seed/sor2); must show no difference in
#                         registers, SR, work RAM (all of it except the
#                         return address slots the reference's BSR/JSR
#                         filled), the sequence of bus writes and device
#                         reads, and cycles (replay_run.c)
#                 mutant  native built with SOR2_MUTANT (a broken copy of
#                         020D0E); must differ (use with ADDR 20D0E)
#                 forced  native built with SOR2_FORCE_INTERPRETER (routines
#                         take their m68k_call paths where they have one,
#                         EXP-0045); must show no difference
#   REPLAY_EVERY (default 1) and REPLAY_MAX (default 256) set the capture
#   spacing and count; each capture is about 64 KiB. REPLAY_RANDOM=1 makes
#   the gaps pseudo-random around REPLAY_EVERY (replay_capture.c).
#   REPLAY_POKE changes every capture's work RAM (or a data register) before
#   both runs, to take paths the route did not (for example "FC42=0004
#   a2+49|=20", or "d0=1234"; the format is in replay_run.c).
#   REPLAY_FIRST_FRAME=N counts and captures only entries from frame N on
#   (EXP-0062), to look at one stretch of a long route.
#   REPLAY_RUN_OPTS adds run_mdrt options to the capture run (for example
#   "--snd-inject 2401 240 256", EXP-0049).
#   REPLAY_Z80_FREE=1 answers the Z80's busy flag ($A01FFD) as clear in
#   both runs (replay_run.c), as at run time.
# Exit 0 when every candidate gives its expected result.
set -eu

if [ "$#" -ne 2 ]; then
    printf 'Usage: %s ADDR OUT_DIR\n' "$0" >&2
    exit 2
fi
addr=$1
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
mkdir -p "$2"
out_dir=$(CDPATH='' cd -- "$2" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
default_route="360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- 60:R 60:- 90:R 60:-"
default_route="$default_route 180:R 120:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB"
route=${ROUTE:-$default_route}
candidates=${CANDIDATES:-aot fault}
srcs="tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt -Itools/host_ref/mdrt"
# NAT_CHECK_ALIGN: every native memory access is checked as a strict
# big-endian target needs it (tools/host_ref/sor2_lifted_seed/native.h); a miss traps.
native_flags="-DREPLAY_NO_AOT -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -Itools/host_ref/sor2_lifted_seed"

cd "$repo_dir"
# Every native routine of the second game (tools/host_ref/sor2_lifted_seed/sor2).
native_srcs=$(echo tools/host_ref/sor2_lifted_seed/sor2/*.c)
# shellcheck disable=SC2086
clang $cflags -DMDRT_TRACE_HOOK tools/host_ref/mdrt/replay_capture.c $srcs -o "$out_dir/capture"
for kind in $candidates; do
    case $kind in
    aot | fault)
        if ! [ -x "$out_dir/replay_run" ]; then
            "$repo_dir/invenv.sh" python -m tools.host_ref.m68k.aot_recomp "$rom" "$out_dir/aot_gen.c" \
                --max-insns "${AOT_MAX_INSNS:-6000}" --profile tools/host_ref/m68k/profiles/sor1_aot_profile.txt >/dev/null
            # shellcheck disable=SC2086
            clang $cflags tools/host_ref/mdrt/replay_run.c $srcs "$out_dir/aot_gen.c" -o "$out_dir/replay_run"
        fi
        ;;
    native)
        # shellcheck disable=SC2086
        clang $cflags $native_flags tools/host_ref/mdrt/replay_run.c tools/host_ref/mdrt/m68k.c $native_srcs \
            -o "$out_dir/replay_native"
        ;;
    mutant)
        # shellcheck disable=SC2086
        clang $cflags $native_flags -DSOR2_MUTANT tools/host_ref/mdrt/replay_run.c tools/host_ref/mdrt/m68k.c $native_srcs \
            -o "$out_dir/replay_mutant"
        ;;
    forced)
        # shellcheck disable=SC2086
        clang $cflags $native_flags -DSOR2_FORCE_INTERPRETER tools/host_ref/mdrt/replay_run.c tools/host_ref/mdrt/m68k.c \
            $native_srcs -o "$out_dir/replay_forced"
        ;;
    *)
        printf 'Unknown candidate: %s\n' "$kind" >&2
        exit 2
        ;;
    esac
done

rm -rf "$out_dir/capture-run"
# shellcheck disable=SC2086
"$out_dir/capture" --capture "$addr:${REPLAY_EVERY:-1}:${REPLAY_MAX:-256}${REPLAY_RANDOM:+:r}" \
    "$out_dir/captures.bin" ${REPLAY_RUN_OPTS-} ntsc-u "$rom" "$out_dir/capture-run" $route > "$out_dir/capture.out"
cat "$out_dir/capture.out"
rm -rf "$out_dir/capture-run"

status=0
for kind in $candidates; do
    case $kind in
    aot | fault) tool="$out_dir/replay_run" arg=$kind want=0 ;;
    native) tool="$out_dir/replay_native" arg=native want=0 ;;
    mutant) tool="$out_dir/replay_mutant" arg=native want=1 ;;
    forced) tool="$out_dir/replay_forced" arg=native want=0 ;;
    esac
    if [ "$kind" = fault ]; then want=1; fi
    rc=0
    "$tool" "$rom" "$out_dir/captures.bin" "$arg" > "$out_dir/$kind.txt" || rc=$?
    # Differences are listed one per line; show the summary and the first few.
    grep -v '^capture [0-9]' "$out_dir/$kind.txt" || true
    grep '^capture [0-9]' "$out_dir/$kind.txt" | head -5 || true
    echo "$kind exit $rc (expected $want)"
    if [ "$rc" -ne "$want" ]; then status=1; fi
done
exit "$status"
