#!/bin/sh
# Whole-route check for the second game's native routines (EXP-0043). Needs
# the cartridge. Builds the interpreter runner twice from the working tree:
# plain, and with tools/host_ref/sor2_lifted_seed/sor2 compiled in (-DMDRT_NATIVE_SOR2, with
# NAT_CHECK_ALIGN so every native memory access is checked as a strict
# big-endian target needs it). Plays the route with the plain build and with
# the native build under --natives sor2, and compares every frame: work RAM
# except the dead stack, and the picture rendered at the end of the frame.
#
# The dead stack of a frame is the bytes from STACK_FLOOR up to, not
# including, that run's A7 at the end of the frame; the live stack from A7
# upward is compared. A differing frame is excused only when the plain run
# was outside its wait loop at that frame's end (work in progress, which the
# two runs, a few cycles apart, stop at different points) and the runs are
# equal again, work RAM and picture, at the next frame where both are in the
# wait loop, or at most SETTLE_FRAMES such frames later (each listed; the
# picture must be equal in them, and work RAM too apart from the one byte
# SETTLE_SKIP, after a stretch the plain run left inside SETTLE_PCS; see
# the parameters). Anything else fails. Both runs' cycle totals are
# printed.
#
# The plain run must also reproduce the totals this route gave before any
# native hook existed (EXP-0042), the proof that the path without a table
# is unchanged for this game. (EXP-0061 changed them: the Z80 driver's
# $1FF6 now comes from the DAC model, so the music holds its drums back
# while a voice plays, as on the reference.)
#
# Usage: tools/host_ref/mdrt/native_parity.sh OUT_DIR
# Environment: ROM and ROUTE (defaults: the second game and EXP-0042's route;
# with others, set the parameters below to match). AOT_C, a translator output
# for exact timing made with --natives, builds the native runner with that
# translated code (-DMDRT_ENABLE_AOT), so the candidate is the translated run
# with natives (EXP-0047, tools/host_ref/mdrt/sor2_parity.sh). Exit 0 when the check
# passes.
#
# Sound (EXP-0049). Both runs log their sound writes (run_mdrt --bus-log: the
# Z80 area, the Z80 bus request and reset registers, the PSG), and the
# number of writes and the hash of their (address, size, value) sequence
# must be equal in every frame. The hashes of the sequence with each write's
# 68000 cycle time, absolute and from the frame's first sound write, are
# compared and the frames where they differ counted (with refresh on they
# differ in most frames: a native routine charges each bus refresh at the
# deadline, not at the original's next instruction start (EXP-0063), so its
# device accesses come a few cycles off; and YM2612 status polls then spin
# a different number of times). Further options:
#   SND_INJECT="FIRST EVERY COUNT"  both runs call the driver's request
#       entry $040008 with D0 = 0, 1, ... before frames FIRST, FIRST + EVERY,
#       ... (run_mdrt --snd-inject); the pre-hook totals are then not checked
#   NO_REFRESH=1  both runs without bus refresh delays (run_mdrt
#       --no-refresh); the pre-hook totals are not checked
#   TIMED=1  also fail on a frame whose frame-relative timed hash differs
#       (absolute times are only counted: after a straddle above, or a
#       vertical interrupt a native routine delays, the runs' phase differs)
#   HOLD_LIFE=1  both runs hold player 1's life (run_mdrt --hold-life), for
#       the coverage bot's routes (EXP-0062); the pre-hook totals are not
#       checked
#   BASE_NATIVES=DIR  the reference run is a native run too, with the native
#       routines in DIR (for example an export of an earlier commit's
#       tools/host_ref/sor2_lifted_seed/sor2), instead of the plain interpreter; the pre-hook
#       totals are not checked
set -eu

# Parameters of this game and route (the second game's USA cartridge, the
# 9,300-frame route of EXP-0042):
# - the wait loop of the main loop (TST.B $FC10 / BNE), PCs seen at a
#   frame's end when the frame's work is done;
IDLE_PCS=${IDLE_PCS:-"001A4E 001A52"}
# - the lowest stack address the interpreter reached on the route (work RAM
#   offset; a throwaway trace probe, EXP-0043);
STACK_FLOOR=${STACK_FLOOR:-FEC8}
# - the plain run's totals before any native hook (EXP-0042, commit eccb90c;
#   with the Z80 driver's $1FF6 from the DAC model since EXP-0061).
EXPECT_PLAIN=${EXPECT_PLAIN:-"9300 frames, 102791946 insns, 1190347266 cycles,|vdp=F52AC1BE,"}
# - wait-loop frames a stretch may stay unequal before it must close
#   (EXP-0045): when the plain run's frame ends inside the object pass
#   ($020BDC), its vertical interrupt lands inside the pass, and the frame
#   counter that the pass reads ($FFFC11, bit 0) changes before the pass
#   reads it; the native pass, one step, reads it first. The two runs then
#   take the two marker orders and leave $FFFC6C (written, never read on the
#   route) differently until the next pass, one frame later. A settling
#   frame is accepted only when (task 7) work RAM is equal apart from the
#   byte at SETTLE_SKIP (the runner's second hash leaves it out), the
#   picture is equal, and the plain run's last frame in the open stretch
#   ended with its PC inside SETTLE_PCS (the object pass and the routines it
#   calls, $020BDC-$021FFF).
SETTLE_FRAMES=${SETTLE_FRAMES:-1}
SETTLE_SKIP=${SETTLE_SKIP:-FC6C}
SETTLE_PCS=${SETTLE_PCS:-"020BDC 021FFF"}

extra=""
if [ -n "${SND_INJECT-}" ]; then
    extra="$extra --snd-inject $SND_INJECT"
fi
if [ "${NO_REFRESH-0}" = 1 ]; then
    extra="$extra --no-refresh"
fi
if [ "${HOLD_LIFE:-0}" = 1 ]; then
    extra="$extra --hold-life"
fi
if [ -n "$extra" ] || [ -n "${BASE_NATIVES-}" ]; then
    EXPECT_PLAIN=${EXPECT_PLAIN_OTHER-}
fi

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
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
srcs="tools/host_ref/mdrt/run_mdrt.c tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt"

cd "$repo_dir"
# Every native routine of the second game (tools/host_ref/sor2_lifted_seed/sor2).
native_srcs=$(echo tools/host_ref/sor2_lifted_seed/sor2/*.c)
if [ -n "${BASE_NATIVES-}" ]; then
    # shellcheck disable=SC2086
    clang $cflags -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN $srcs "$BASE_NATIVES"/*.c -o "$out_dir/interp"
    base_opts="--natives sor2"
else
    # shellcheck disable=SC2086
    clang $cflags $srcs -o "$out_dir/interp"
    base_opts=""
fi
if [ -n "${AOT_C-}" ]; then
    native_srcs="$native_srcs -DMDRT_ENABLE_AOT $AOT_C"
fi
# shellcheck disable=SC2086
clang $cflags -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN $srcs $native_srcs -o "$out_dir/native"

play() { # NAME BINARY [OPTIONS...]
    name=$1
    bin=$2
    shift 2
    rm -rf "$out_dir/$name-run"
    # shellcheck disable=SC2086
    "$out_dir/$bin" "$@" $extra --no-ppm --frame-hash "$out_dir/$name.hash" --stack-floor "$STACK_FLOOR" \
        --hash-skip "$SETTLE_SKIP" --bus-log "$out_dir/$name.bus" \
        ntsc-u "$rom" "$out_dir/$name-run" $ROUTE > "$out_dir/$name.out"
    rm -rf "$out_dir/$name-run"
    printf '%s %s\n' "$name" "$(cat "$out_dir/$name.out")"
}
# shellcheck disable=SC2086
play plain interp $base_opts
play native native --natives sor2

status=0
summary=$(cat "$out_dir/plain.out")
old_ifs=$IFS
IFS='|'
for want in $EXPECT_PLAIN; do
    case $summary in
    *"$want"*) ;;
    *)
        echo "FAIL: the plain run does not reproduce the pre-hook totals ($want)"
        status=1
        ;;
    esac
done
IFS=$old_ifs

# Both runs' cycle totals. They need not be equal (task 7): a native call
# charges the bus refreshes due inside it as if each fell on an instruction
# start, so the refresh phase, and with it the wait loop's phase at the
# end of a frame, can move by a few cycles. On a long route that is enough,
# now and then, to move the end of the frame's work across the vertical
# interrupt (EXP-0063: a frame whose work the plain run finishes within
# tens of cycles of it); NO_REFRESH=1 runs show the native routines exact.
printf 'cycles: plain %s, native %s\n' \
    "$(sed -n 's/.* insns, \([0-9]*\) cycles,.*/\1/p' "$out_dir/plain.out")" \
    "$(sed -n 's/.* insns, \([0-9]*\) cycles,.*/\1/p' "$out_dir/native.out")"

# Sound writes, per frame: count, sequence, timed and frame-relative hashes.
printf 'sound writes: plain %s, native %s\n' \
    "$(sed -n 's/.*\(zram_w=[0-9]* ym_w=[0-9]* psg_w=[0-9]*\).*/\1/p' "$out_dir/plain.out")" \
    "$(sed -n 's/.*\(zram_w=[0-9]* ym_w=[0-9]* psg_w=[0-9]*\).*/\1/p' "$out_dir/native.out")"
# Columns: frame count sequence timed relative cumulative. A frame whose
# sequence differs is accepted when the run's whole sequence so far
# (cumulative) is equal again within the next two frames: the driver's work
# straddled a frame's end in one run (its 68000 code is cut by the frame end,
# the native routine is one step), so writes moved to the next frame. Those
# frames are listed and left out of the relative-time comparison.
paste -d' ' "$out_dir/plain.bus" "$out_dir/native.bus" | awk -v timed="${TIMED-0}" '
    {
        if ($1 != $7) { print "FAIL: sound log frame numbers differ at line " NR; bad = 1; exit }
        if (open && $6 == $12) {
            printf "  frames %s-%s: sound writes moved across the frame end, sequence equal again\n", start, $1
            open = 0; straddle++
            next
        }
        if (open && $1 - start >= 2) {
            printf "FAIL: frame %s: sound write sequence differs and is not equal again by frame %s\n", start, $1
            bad = 1; open = 0
        }
        if (open) next
        if ($2 != $8 || $3 != $9) {
            if ($6 == $12) {
                printf "FAIL: frame %s: sound write sequence differs\n", $1
                bad = 1
            } else {
                open = 1; start = $1
            }
            next
        }
        if ($4 != $10) { t++; if (t <= 20) tl = tl " " $1 }
        if ($5 != $11) { r++; if (r <= 20) rl = rl " " $1 }
    }
    END {
        if (open) { printf "FAIL: frame %s: sound write sequence never equal again\n", start; bad = 1 }
        printf "sound log: frames %d, sequence straddles %d, timed differences %d, relative-time differences %d\n", \
            NR, straddle, t, r
        if (t > 0) printf "  timed differ (first 20):%s\n", tl
        if (r > 0) printf "  relative-time differ (first 20):%s\n", rl
        if (timed + 0 && r > 0) { print "FAIL: frame-relative sound write times differ (TIMED=1)"; bad = 1 }
        exit bad
    }' > "$out_dir/sound.txt" || status=1
cat "$out_dir/sound.txt"

# Lines: frame pc a7 ram picture ram-without-SETTLE_SKIP. Classify every frame.
paste -d' ' "$out_dir/plain.hash" "$out_dir/native.hash" | awk -v idle="$IDLE_PCS" \
    -v settle="$SETTLE_FRAMES" -v pcs="$SETTLE_PCS" -v skip="$SETTLE_SKIP" '
    BEGIN {
        n = split(idle, list, " "); for (i = 1; i <= n; i++) is_idle[list[i]] = 1
        split(pcs, range, " "); lo = "x" range[1]; hi = "x" range[2]
    }
    {
        frame = $1
        if ($7 != frame) { print "FAIL: frame numbers differ at line " NR; bad = 1; exit }
        ram_diff = $4 != $10
        pic_diff = $5 != $11
        skip_diff = $6 != $12
        both_idle = ($2 in is_idle) && ($8 in is_idle)
        if (open && both_idle && ram_diff && !pic_diff && settled < settle + 0) {
            # Both waiting, work RAM still unequal: allowed SETTLE_FRAMES times,
            # only in the SETTLE_SKIP byte, after a stretch ending in SETTLE_PCS.
            if (skip_diff || ("x" last_pc) < lo || ("x" last_pc) > hi) {
                printf "FAIL: frame %s: both in the wait loop, work RAM differs (outside %s: %s; plain PC %s at frame %s)\n", \
                    frame, skip, skip_diff ? "yes" : "no", last_pc, last
                bad = 1
                open = 0
                next
            }
            settled++
            settling++
            printf "  frame %s: both in the wait loop, work RAM differs in %s only, picture equal (settling %d of %d)\n", \
                frame, skip, settled, settle
            next
        }
        if (open && both_idle) {
            # The first frame since the stretch began where both are waiting.
            if (ram_diff || pic_diff) {
                printf "FAIL: frames %s-%s: not equal again at frame %s (both in the wait loop)\n", \
                    start, last, frame
                bad = 1
            } else {
                printf "  excused frames %s-%s: equal again at frame %s\n", start, last, frame
            }
            open = 0
        }
        if (ram_diff || pic_diff) {
            if (!($2 in is_idle)) {
                excused++
                printf "  frame %s: plain PC %s, native PC %s, work RAM %s, picture %s\n", \
                    frame, $2, $8, ram_diff ? "differs" : "equal", pic_diff ? "differs" : "equal"
                if (!open) { open = 1; start = frame; settled = 0 }
                last = frame
                last_pc = $2
                if (pic_diff) pictures++
            } else {
                printf "FAIL: frame %s differs with the plain run in its wait loop (PC %s)\n", frame, $2
                bad = 1
            }
        }
    }
    END {
        if (open) { printf "FAIL: frames %s-%s never equal again\n", start, last; bad = 1 }
        printf "frames compared %d, excused %d (picture differing in %d), settling %d\n", \
            NR, excused, pictures, settling
        exit bad
    }' > "$out_dir/compare.txt" || status=1
cat "$out_dir/compare.txt"
if [ "$status" -eq 0 ]; then
    echo "NATIVE PARITY OK"
fi
exit "$status"
