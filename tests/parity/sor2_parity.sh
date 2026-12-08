#!/bin/sh
# Host parity of the lifted SoR2 routines in src/sor2/game/ (M2.2b; master
# plan §5.2 item 4). Needs the cartridge.
#
# For every routine tagged "@routine $XXXXXX" in src/sor2/game/:
#   1. capture calls on the lag-free reference: 512 spread over Stage 1 of the
#      two-player route (research/m2.2a-routes/2p-ab-brawl.txt, from tick
#      1623) and 128 on the mid-game join script
#      (tests/parity/scripts/sor2_p2_join.txt, from tick 2100); an entry
#      whose spec says "@nohold-every N" also 256 on the same route without
#      --hold-life, cut at tools/decomp/sor2_m22b.py's NOHOLD_TICKS (the
#      players' deaths, continues, initials and game over, back to the
#      title);
#   2. replay each capture on the 68000 interpreter and the lifted C
#      (tests/parity/sor2_parity.c, clang -fsanitize=address,undefined, and
#      SOR2_CHECK_ALIGN: an odd word address stops the run), with
#      cartridge data from a freshly built CORE_US.PAK;
#   3. replay again with the routine's sweeps (its spec file), which move the
#      captured state across paths the route seldom takes.
# Failure case: each routine's mutants (a copy of its source with one
# deliberate error) must fail the same replays.
# An entry whose spec says "@whole-game" (the reset $000208 and the main loop
# $00046A: no replay can enter them) takes its result from the host
# whole-game native run instead (tests/parity/sor2_native_run.sh, run once).
#
# Usage: tests/parity/sor2_parity.sh OUT_DIR
#   ROM      default local/inputs/streets-of-rage-2-usa.md
#   CORE     a CORE_US.PAK to use instead of building one
#   ENTRIES  only these entries (space-separated, e.g. "0053EA 004B18");
#            default every tagged routine. The gate runs them all.
#   CAPS_CACHE  a directory of captures to reuse and add to (below)
#   NATIVE_RUN  the native run's report (its native_run.txt) to use instead
#            of running it here
# Writes OUT_DIR/parity.txt; its last line is "parity: PASS" or
# "parity: FAIL". Exit 0 only on PASS.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
cd "$repo_dir"
m=tools/host_ref/mdrt
game=src/sor2/game
report="$out/parity.txt"
: > "$report"

entries=${ENTRIES:-$(grep -ho '@routine \$[0-9A-Fa-f]\{6\}' $game/*.c | cut -c11- | sort -u)}
whole_game() { grep -q '^ \* @whole-game' "tests/parity/sor2/$1.c" 2>/dev/null; }
replays=0 # 1: some entry is captured and replayed (else nothing is built)
native=0  # 1: some entry takes the native run's result
for e in $entries; do
    if whole_game "$e"; then native=1; else replays=1; fi
done

core=${CORE:-} # a CORE_US.PAK built before (a worktree has no local/vendor-src)
if [ -z "$core" ] && [ "$replays" = 1 ]; then
    "$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$out/packs" --rom "$rom" --no-jp \
        --work "$out/pack-work" > "$out/pack.out"
    core="$out/packs/SOR2/CORE_US.PAK"
fi
if [ "$replays" = 1 ]; then
    clang -std=c11 -Wall -Wextra -Werror -O2 -I$m -DMDRT_TRACE_HOOK $m/replay_capture.c $m/m68k.c \
        $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c -o "$out/capture"
fi

# The @whole-game entries' result: the last line of the native run's report,
# from NATIVE_RUN or from one run here.
native_verdict=
if [ "$native" = 1 ]; then
    if [ -n "${NATIVE_RUN:-}" ]; then
        native_report=$NATIVE_RUN
    else
        native_report="$out/native/native_run.txt"
        ROM="$rom" CORE="$core" tests/parity/sor2_native_run.sh "$out/native" > "$out/native.out" 2>&1 || true
    fi
    native_verdict=$(tail -n 1 "$native_report" 2>/dev/null || true)
fi

runner() { # OUT REPLACED_SOURCE REPLACEMENT [extra clang flags]
    r_out=$1
    r_old=$2
    r_src=$3
    shift 3
    # shellcheck disable=SC2046
    clang -std=c11 -Wall -Wextra -Werror -I$m -Isrc/common -I$game -DREPLAY_NO_MAIN -DREPLAY_NO_AOT -DSOR2_CHECK_ALIGN \
        "$@" tests/parity/sor2_parity.c tests/parity/sor2_boundary.c tests/parity/sor2/*.c $(ls $game/*.c | grep -v "^$r_old\$") $([ "$r_src" = none ] || echo "$r_src") \
        src/common/sat_spak.c src/common/sat_crc32.c src/common/sor_game_mem.c \
        $m/replay_run.c $m/m68k.c -o "$r_out" -Itests/parity
}
if [ "$replays" = 1 ]; then
    runner "$out/sor2_parity" none none -O1 -g -fsanitize=address,undefined \
        -fno-sanitize-recover=undefined
fi

# The route without --hold-life, cut where the title gives way to the demo
# (tools/decomp/sor2_m22b.py's NOHOLD_TICKS, before the demo).
if [ "$replays" = 1 ]; then
    "$repo_dir/invenv.sh" python -m tools.decomp.sor2_m22b nohold-script "$out/nohold.txt"
fi

# CAPS_CACHE, when set, is a directory shared by parity runs (several
# worktrees may share one): a capture depends only on the reference, the
# cartridge, the script and the capture's arguments, never on the lifted
# code, so one taken before is reused. The key holds the reference's
# sources, so a change to tools/host_ref/mdrt/ takes fresh captures.
ref_hash=
if [ -n "${CAPS_CACHE:-}" ]; then
    mkdir -p "$CAPS_CACHE"
    ref_hash=$(cat $m/replay_capture.c $m/m68k.c $m/m68k.h $m/md_bus.c $m/md_vdp.c $m/md_render.c \
        $m/md_dac.c $m/*.h "$rom" | shasum -a 256 | cut -d ' ' -f 1)
fi
capture() { # ENTRY FIRST_TICK EVERY MAX SCRIPT FILE [run_mdrt options]
    entry=$1 first=$2 every=$3 max=$4 script=$5 file=$6
    shift 6
    key=
    if [ -n "$ref_hash" ]; then
        key=$(printf '%s\n' "$ref_hash" "$entry" "$first" "$every" "$max" \
            "$(shasum -a 256 < "$script")" "$*" | shasum -a 256 | cut -d ' ' -f 1)
        if [ -f "$CAPS_CACHE/$key.caps" ] && [ -f "$CAPS_CACHE/$key.out" ]; then
            cp "$CAPS_CACHE/$key.caps" "$file"
            cp "$CAPS_CACHE/$key.out" "$file.out"
            tail -n 1 "$file.out"
            return
        fi
    fi
    rm -rf "$out/capture-run"
    REPLAY_FIRST_FRAME=$first "$out/capture" --capture "$entry:$every:$max:r" "$file" \
        --no-ppm "$@" --lag-free --timing exact --script "$script" ntsc-u "$rom" \
        "$out/capture-run" > "$file.out"
    rm -rf "$out/capture-run"
    if [ -n "$key" ]; then
        cp "$file" "$CAPS_CACHE/$key.caps.$$" && mv "$CAPS_CACHE/$key.caps.$$" "$CAPS_CACHE/$key.caps"
        cp "$file.out" "$CAPS_CACHE/$key.out.$$" && mv "$CAPS_CACHE/$key.out.$$" "$CAPS_CACHE/$key.out"
    fi
    tail -n 1 "$file.out"
}

# Each entry's spec (tests/parity/sor2/XXXXXX.c): capture spacing, sweeps
# and mutants, one "@every", "@sweep" or "@mutant" line each in its first
# comment (tests/parity/sor2_parity_entry.h). Sweeps are "OFFSET FROM TO
# [--step N] [--poke OFFSET DELTA]..." on the entry's object register's
# words, or on work RAM when the offset is an address $FFxxxx; a sweep runs
# on the first 128 captures unless it gives its own --max. "@from TICK"
# starts the route's captures at that tick (default 1623, Stage 1's start;
# lower for the title, menus and boot); "@join-every N" spaces the join
# script's captures (default 20; 1 for an entry it calls once);
# "@nohold-every N" spaces the captures on the route without --hold-life
# (none without it), from "@nohold-from TICK" (default 1623). "@route NAME"
# captures on research/m2.2a-routes/NAME.txt instead of 2p-ab-brawl (M2.2c:
# code only another route runs; tools/decomp/sor2_m22c.py names it): the
# whole-game bot routes (1p-*, 2p-*) with --hold-life, duel,
# continue-gameover and options without it.
spec() { # ENTRY KEY
    sed -n "s/^ \* @$2 //p" "tests/parity/sor2/$1.c"
}
every() {
    n=$(spec "$1" every)
    echo "${n:-750}"
}
sweeps() { spec "$1" sweep; }
from_tick() { # @from TICK: route captures start there (title, menus, boot)
    n=$(spec "$1" from)
    echo "${n:-1623}"
}
join_every() { # @join-every N: the join script's capture spacing
    n=$(spec "$1" join-every)
    echo "${n:-20}"
}
nohold_from() {
    n=$(spec "$1" nohold-from)
    echo "${n:-1623}"
}
mutants() { spec "$1" mutant; }
route_name() { # @route NAME: the route the captures come from
    n=$(spec "$1" route)
    echo "${n:-2p-ab-brawl}"
}
route_hold() { # the whole-game bot routes run with the life held
    case $1 in 1p-* | 2p-*) echo --hold-life ;; esac
}

# A mutant run with a CPU time limit: one that loops forever is caught
# (killed), not left to hang the run.
mutant_run() { # CAPS [options]
    (ulimit -t 120; "$out/mutant" "$rom" "$core" "$@") > /dev/null 2>&1
}

ok=1
for e in $entries; do
    if [ ! -f "tests/parity/sor2/$e.c" ]; then
        printf '%s FAIL: no spec tests/parity/sor2/%s.c\n' "$e" "$e" >> "$report"
        ok=0
        continue
    fi
    if whole_game "$e"; then
        if [ "$native_verdict" = "native run: PASS" ]; then
            printf '%s plain pass: the whole-game native run passes (%s)\n' "$e" "$native_report" >> "$report"
        else
            printf '%s FAIL: the whole-game native run does not pass ("%s" in %s)\n' "$e" \
                "$native_verdict" "$native_report" >> "$report"
            ok=0
        fi
        continue
    fi
    caps="$out/$e.caps"
    # "@capture-at XXXXXX": captures at a sibling entry (the same caller
    # and object register), replayed from this entry (--as), for a handler
    # no route runs; its sweeps set the state the handler expects.
    at=$(spec "$e" capture-at | tr -d '$')
    at=${at:-$e}
    rn=$(route_name "$e")
    if [ ! -f "research/m2.2a-routes/$rn.txt" ]; then
        printf '%s FAIL: no route research/m2.2a-routes/%s.txt\n' "$e" "$rn" >> "$report"
        ok=0
        continue
    fi
    # shellcheck disable=SC2046
    printf '%s route %s\n' "$e" "$(capture "$at" "$(from_tick "$e")" "$(every "$e")" 512 "research/m2.2a-routes/$rn.txt" \
        "$caps.route" $(route_hold "$rn"))" >> "$report"
    printf '%s join %s\n' "$e" "$(capture "$at" 2100 "$(join_every "$e")" 128 tests/parity/scripts/sor2_p2_join.txt \
        "$caps.join")" >> "$report"
    : > "$caps.nohold"
    if [ -n "$(spec "$e" nohold-every)" ]; then
        printf '%s nohold %s\n' "$e" "$(capture "$at" "$(nohold_from "$e")" "$(spec "$e" nohold-every)" 256 \
            "$out/nohold.txt" "$caps.nohold")" >> "$report"
    fi
    cat "$caps.route" "$caps.join" "$caps.nohold" > "$caps"
    rm -f "$caps.route" "$caps.join" "$caps.nohold"
    # Device reads are always answered, the same for both runs, so a path
    # through a sound request (the driver polls the Z80 bus) replays and is
    # compared; a candidate that leaves out or reorders a read differs.
    allow=--device-reads
    if [ "$at" != "$e" ]; then allow="$allow --as $e"; fi
    if grep -q '^ \* @unreplayable' "tests/parity/sor2/$e.c"; then allow="$allow --allow-unreplayable"; fi
    if grep -q '^ \* @through-waits' "tests/parity/sor2/$e.c"; then allow="$allow --through-waits"; fi
    if grep -q '^ \* @export-console' "tests/parity/sor2/$e.c"; then allow="$allow --export-console"; fi
    if grep -q '^ \* @through-dma' "tests/parity/sor2/$e.c"; then allow="$allow --through-dma"; fi
    if grep -q '^ \* @through-tiles' "tests/parity/sor2/$e.c"; then allow="$allow --through-tiles"; fi
    if grep -q '^ \* @interrupt' "tests/parity/sor2/$e.c"; then allow="$allow --interrupt"; fi
    # "@dead FROM TO": work RAM bytes nothing reads, left out of the compare.
    while read -r dead; do [ -z "$dead" ] || allow="$allow --dead $dead"; done <<EOF_DEAD
$(spec "$e" dead | tr -d '$')
EOF_DEAD
    # shellcheck disable=SC2086
    if [ ! -s "$caps" ]; then
        printf '%s FAIL: no calls captured (lower @every; the route may not call it)\n' "$e" >> "$report"
        ok=0
        continue
    fi
    if "$out/sor2_parity" "$rom" "$core" "$caps" $allow > "$out/$e.plain.txt" 2> "$out/$e.plain.err"; then
        r=pass
    else
        r=FAIL; ok=0
    fi
    printf '%s plain %s: %s\n' "$e" "$r" "$(tail -n 1 "$out/$e.plain.txt")" >> "$report"
    if [ "$r" = FAIL ] && [ -s "$out/$e.plain.err" ]; then
        # A crash (a sanitizer report) leaves no summary line: show where.
        grep -m 3 -E 'ERROR|SUMMARY|#[0-9] ' "$out/$e.plain.err" | sed "s/^/$e   /" >> "$report" || true
    fi
    if [ "$r" = FAIL ]; then
        printf '%s mutants not run: the plain replay fails\n' "$e" >> "$report"
        rm -f "$caps"
        continue
    fi
    sweeps "$e" > "$out/$e.sweeps"
    sweep_ok=1
    while read -r sweep; do
        # shellcheck disable=SC2086
        if "$out/sor2_parity" "$rom" "$core" "$caps" $allow --max 128 --sweep $sweep > "$out/$e.sweep.txt"
        then r=pass; else r=FAIL; ok=0; sweep_ok=0; fi
        printf '%s sweep [%s] %s: %s\n' "$e" "$sweep" "$r" "$(tail -n 1 "$out/$e.sweep.txt")" >> "$report"
    done < "$out/$e.sweeps"
    if [ "$sweep_ok" = 0 ]; then
        # A mutant would fail the failing sweep too and count as rejected.
        printf '%s mutants not run: a sweep fails\n' "$e" >> "$report"
        rm -f "$caps"
        continue
    fi
    src=$(grep -l "@routine \$$e" $game/*.c || true)
    mutants "$e" > "$out/$e.mutants"
    if [ -z "$src" ] && [ -s "$out/$e.mutants" ]; then
        printf '%s FAIL: mutants but no source tagged @routine $%s\n' "$e" "$e" >> "$report"
        ok=0
        : > "$out/$e.mutants"
    fi
    while read -r expr; do
        sed "$expr" "$src" > "$out/mutant.c"
        if cmp -s "$out/mutant.c" "$src"; then
            printf '%s mutant [%s] FAIL: the expression changed nothing\n' "$e" "$expr" >> "$report"
            ok=0
            continue
        fi
        # Warnings are not errors here: a mutant may leave a parameter unused.
        if ! runner "$out/mutant" "$src" "$out/mutant.c" -O2 -Wno-error 2> "$out/mutant.err"; then
            printf '%s mutant [%s] FAIL: does not compile (%s)\n' "$e" "$expr" \
                "$(grep -m 1 error: "$out/mutant.err")" >> "$report"
            ok=0
            continue
        fi
        caught=0
        # shellcheck disable=SC2086
        if ! mutant_run "$caps" $allow; then caught=1; fi
        while read -r sweep; do
            # shellcheck disable=SC2086
            if ! mutant_run "$caps" $allow --max 128 --sweep $sweep; then caught=1; fi
        done < "$out/$e.sweeps"
        if [ "$caught" = 1 ]; then r="rejected"; else r="NOT REJECTED"; ok=0; fi
        printf '%s mutant [%s] %s\n' "$e" "$expr" "$r" >> "$report"
    done < "$out/$e.mutants"
    rm -f "$caps" "$out/mutant" "$out/mutant.c"
done
if [ -z "$entries" ]; then
    echo "no lifted routines" >> "$report"
    ok=0
fi
if [ "$ok" = 1 ]; then echo "parity: PASS" >> "$report"; else echo "parity: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
