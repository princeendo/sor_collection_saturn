#!/bin/sh
# The host whole-game native run of SoR2's lifted slice (M2.2b): the reset
# ($000208), the main loop ($00046A) and every lifted routine together,
# compared with the lag-free reference tick by tick
# (tests/parity/sor2_native_run.c says what is compared, where and how).
# Needs the cartridge.
#
# Runs:
#   route  research/m2.2a-routes/2p-ab-brawl.txt with --hold-life, boot to
#          the end of Stage 1 (tick 15490)
#   join   tests/parity/scripts/sor2_p2_join.txt, whole; the native work
#          RAM at the join tick (2161) goes to OUT_DIR/join-2161.wram, the
#          CANDIDATE that tools/decomp/sor2_m22b.py p2-join takes
#   nohold the route without --hold-life, boot to the title after the game
#          over (tools/decomp/sor2_m22b.py's NOHOLD_TICKS): the players'
#          deaths, continues, initials entry and the best players screen
# Failure cases (each must differ from the reference):
#   idle    the native side reads sor2_p2_idle.txt's pads while the
#           reference plays the join script: the first differing tick must
#           be the join tick or later
#   mutant  one deliberate error in a hot lifted routine (the first
#           @mutant line of tests/parity/sor2/$MUTANT_ENTRY.c) on the route
#   lost-tick rule (D-107; the route's lost ticks must be the reference's
#   lag ticks, listed in the report), each on the route:
#     norule  the rule off (NR_NO_RULE=1): must differ at tick 665
#     over    SOR2_LOST_TICK_WORDS 6753, above the longest lagging DMA
#             (6,752 words): must differ at tick 665
#     under   SOR2_LOST_TICK_WORDS 3840, the longest display-on DMA that
#             does not lag (ticks 1639, 15105): must differ at 1639
#
# Usage: tests/parity/sor2_native_run.sh OUT_DIR
#   ROM           default local/inputs/streets-of-rage-2-usa.md
#   CORE          a CORE_US.PAK whose folder holds the other packs, instead
#                 of building them (as tests/parity/sor2_parity.sh)
#   MUTANT_ENTRY  default 010F0C
# Writes OUT_DIR/native_run.txt; its last line is "native run: PASS" or
# "native run: FAIL". Exit 0 only on PASS.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
mutant_entry=${MUTANT_ENTRY:-010F0C}
cd "$repo_dir"
m=tools/host_ref/mdrt
game=src/sor2/game
report="$out/native_run.txt"
: > "$report"

if [ -n "${CORE:-}" ]; then
    packs=$(dirname -- "$CORE")
else
    "$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$out/packs" --rom "$rom" --no-jp \
        --work "$out/pack-work" > "$out/pack.out"
    rm -rf "$out/pack-work"
    packs="$out/packs/SOR2"
fi

build() { # OUT REPLACED_SOURCE REPLACEMENT [extra clang flags]
    b_out=$1
    b_old=$2
    b_src=$3
    shift 3
    # shellcheck disable=SC2046
    clang -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=undefined \
        -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -DSAT_PAD_HOST -DSOR2_CHECK_ALIGN -DSOR2_MAX_PACKS=24u "$@" \
        -I$m -Isrc/common -I$game -Isrc/sor2/render -Isrc/sor2/saturn \
        tests/parity/sor2_native_run.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
        $(ls $game/*.c | grep -v "^$b_old\$") $([ "$b_src" = none ] || echo "$b_src") \
        src/sor2/saturn/sor2_sat_io.c src/sor2/render/sor2_vdp_port.c src/sor2/render/sor2_vdp_port_source.c \
        src/common/sat_spak.c src/common/sat_crc32.c src/common/sor_game_mem.c src/common/sor_fiber.c \
        src/common/sor_fiber_host.c -o "$b_out"
}
build "$out/sor2_native_run" none none

run() { # NAME BINARY SCRIPT [options]: OUT_DIR/NAME.out; status 0 on a pass
    r_name=$1
    r_bin=$2
    r_script=$3
    shift 3
    "$r_bin" "$@" "$rom" "$packs" "$r_script" "$out" > "$out/$r_name.out" 2>&1
}
# The first tick that differed, or nothing.
first_diff() { sed -n 's/^tick \([0-9]*\): the native run differs.*/\1/p' "$out/$1.out" | head -n 1; }
summary() { grep '^native run ' "$out/$1.out" | tail -n 1; }

ok=1
if run route "$out/sor2_native_run" research/m2.2a-routes/2p-ab-brawl.txt --hold-life --ticks 15490; then
    printf 'route pass: %s\n' "$(summary route)" >> "$report"
    printf 'route lost ticks: %s\n' \
        "$(sed -n 's/^tick \([0-9]*\): lost tick.*/\1/p' "$out/route.out" | tr '\n' ' ')" >> "$report"
else
    ok=0
    printf 'route FAIL: %s\n' "$(summary route)" >> "$report"
    grep -E '^tick |^  tick ' "$out/route.out" | grep -v ': lost tick (the stage DMA rule), the reference lags too' | head -n 12 | sed 's/^/route   /' >> "$report" || true
fi
rm -f "$out/join-2161.wram"
if run join "$out/sor2_native_run" tests/parity/scripts/sor2_p2_join.txt --wram-at 2161 "$out/join-2161.wram"; then
    printf 'join pass: %s\n' "$(summary join)" >> "$report"
    printf 'join lost ticks: %s\n' \
        "$(sed -n 's/^tick \([0-9]*\): lost tick.*/\1/p' "$out/join.out" | tr '\n' ' ')" >> "$report"
else
    ok=0
    printf 'join FAIL: %s\n' "$(summary join)" >> "$report"
    grep -E '^tick |^  tick ' "$out/join.out" | grep -v ': lost tick (the stage DMA rule), the reference lags too' | head -n 12 | sed 's/^/join   /' >> "$report" || true
fi
nohold_ticks=$("$repo_dir/invenv.sh" python -c "from tools.decomp.sor2_m22b import NOHOLD_TICKS as t; print(t)")
if run nohold "$out/sor2_native_run" research/m2.2a-routes/2p-ab-brawl.txt --ticks $((nohold_ticks - 1)); then
    printf 'nohold pass: %s\n' "$(summary nohold)" >> "$report"
else
    ok=0
    printf 'nohold FAIL: %s\n' "$(summary nohold)" >> "$report"
    grep -E '^tick |^  tick ' "$out/nohold.out" | grep -v ': lost tick (the stage DMA rule), the reference lags too' | head -n 12 | sed 's/^/nohold   /' >> "$report" || true
fi

# Failure case 1: player 2 idle on the native side only.
run idle "$out/sor2_native_run" tests/parity/scripts/sor2_p2_join.txt \
    --native-script tests/parity/scripts/sor2_p2_idle.txt || true
t=$(first_diff idle)
if [ -n "$t" ] && [ "$t" -ge 2161 ]; then
    printf 'failure idle rejected: player 2 idle on the native side first differs at tick %s (join tick 2161)\n' \
        "$t" >> "$report"
else
    ok=0
    printf 'failure idle NOT REJECTED: first differing tick "%s" (must be 2161 or later)\n' "$t" >> "$report"
fi

# Failure case 2: a mutant of a hot routine.
spec="tests/parity/sor2/$mutant_entry.c"
expr=$(sed -n 's/^ \* @mutant //p' "$spec" | head -n 1)
src=$(grep -l "@routine \$$mutant_entry" $game/*.c || true)
if [ -z "$expr" ] || [ -z "$src" ]; then
    ok=0
    printf 'failure mutant FAIL: no @mutant line or source for $%s\n' "$mutant_entry" >> "$report"
else
    sed "$expr" "$src" > "$out/mutant.c"
    if cmp -s "$out/mutant.c" "$src" || ! build "$out/mutant" "$src" "$out/mutant.c" 2> "$out/mutant.err"; then
        ok=0
        printf 'failure mutant FAIL: [%s] changed nothing or does not build\n' "$expr" >> "$report"
    elif run mutant "$out/mutant" research/m2.2a-routes/2p-ab-brawl.txt --hold-life --ticks 15490; then
        ok=0
        printf 'failure mutant NOT REJECTED: $%s [%s]\n' "$mutant_entry" "$expr" >> "$report"
    else
        printf 'failure mutant rejected: $%s [%s] first differs at tick %s\n' "$mutant_entry" "$expr" \
            "$(first_diff mutant)" >> "$report"
    fi
    rm -f "$out/mutant" "$out/mutant.c" "$out/mutant.err"
fi

# Failure cases 3-5: the lost-tick rule off, its threshold too high, too low.
lost_case() { # NAME EXPECTED_FIRST_TICK(or "any") BINARY [env]
    l_name=$1
    l_want=$2
    l_bin=$3
    shift 3
    if env "$@" "$l_bin" --hold-life --ticks 15490 "$rom" "$packs" research/m2.2a-routes/2p-ab-brawl.txt "$out" \
        > "$out/$l_name.out" 2>&1; then
        ok=0
        printf 'failure %s NOT REJECTED\n' "$l_name" >> "$report"
        return
    fi
    l_t=$(first_diff "$l_name")
    l_mis=$(sed -n 's/^tick \([0-9]*\): lost-tick mismatch: \(.*\)/\1 (\2)/p' "$out/$l_name.out" | head -n 1)
    if [ -z "$l_t" ] || { [ "$l_want" != any ] && [ "$l_t" != "$l_want" ]; }; then
        ok=0
        printf 'failure %s FAIL: first differing tick "%s" (want %s)\n' "$l_name" "$l_t" "$l_want" >> "$report"
    else
        printf 'failure %s rejected: first differs at tick %s; first mismatch at tick %s\n' "$l_name" "$l_t" \
            "$l_mis" >> "$report"
    fi
}
lost_case norule 665 "$out/sor2_native_run" NR_NO_RULE=1
build "$out/lost-over" none none -DSOR2_LOST_TICK_WORDS=6753u
lost_case over 665 "$out/lost-over"
build "$out/lost-under" none none -DSOR2_LOST_TICK_WORDS=3840u
lost_case under 1639 "$out/lost-under"
rm -f "$out/lost-over" "$out/lost-under"

if [ "$ok" = 1 ]; then echo "native run: PASS" >> "$report"; else echo "native run: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
