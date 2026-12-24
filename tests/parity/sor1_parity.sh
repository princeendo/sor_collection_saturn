#!/bin/sh
# Host parity of the lifted SoR1 routines in src/sor1/game/ (M3.2). Needs the
# cartridge.
#
# One replay of each route captures a random sample of the calls of every
# entry asked for (tools/host_ref/mdrt/capture_set.c). Then, as in
# sor2_parity.sh, each capture runs on the 68000 interpreter and the lifted C
# (sor2_parity.c built with sor1_parity_names.h, ASan and UBSan, device reads
# always answered), must give the same work RAM and device accesses, and again
# with the sweeps of the entry's spec; every @mutant of the spec must fail.
# An entry without a mutant fails.
#
# Specs (tests/parity/sor1/XXXXXX.c) take these directives of
# sor2_parity_entry.h: @sweep, @mutant, @capture-at, @unreplayable, @dead,
# @through-waits, @interrupt and @whole-game (code that never returns, such as the
# reset and the main loop: tests/parity/sor1_native_run.sh checks it instead, once).
#
# Usage: tests/parity/sor1_parity.sh OUT_DIR
#   ROM         default local/inputs/streets-of-rage-world.gen
#   CORE        a CORE.PAK built before, beside its PLAYERS.PAK and ART.PAK
#   ENTRIES     only these entries (space-separated); default every tag
#   ROUTES      only these routes; default all of research/m3.1b-routes/ but
#               2p-souther-fault, which ends in the game's own crash
#   MAX         calls kept of each entry on each route (default 32)
#   NATIVE_RUN  a report of sor1_native_run.sh to use for the @whole-game entries
#   JOBS        route replays, compilers and entries at once (default 4)
#   CAPS_CACHE  a directory of captures to reuse and add to
# Writes OUT_DIR/parity.txt; its last line is "parity: PASS" or
# "parity: FAIL". Exit 0 only on PASS.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1/caps"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
cd "$repo_dir"
m=tools/host_ref/mdrt
game=src/sor1/game
specs=tests/parity/sor1
max=${MAX:-32}
jobs=${JOBS:-4}
report="$out/parity.txt"
: > "$report"
# A stopped run leaves objects and claimed entries: none may reach this one.
rm -rf "${out:?}/san" "${out:?}/plain" "${out:?}/work"
# A background job ignores Ctrl-C: stop them all when the script ends.
stop_tree() {
    kids=$(pgrep -P "$1" || true)
    [ "$1" = "$$" ] || kill "$1" 2> /dev/null || true
    for k in $kids; do stop_tree "$k"; done
}
trap 'stop_tree $$' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
ok=1
# shellcheck source=tools/decomp/sor1_routes.sh
. tools/decomp/sor1_routes.sh
say() { printf '%s\n' "$*" >> "$report"; }
fail() { say "$*"; ok=0; }
spec() { sed -n "s/^ \* @$2 //p" "$specs/$1.c"; }
flag() { grep -q "^ \* @$2" "$specs/$1.c"; }

entries=${ENTRIES:-$(grep -ho '@routine \$[0-9A-Fa-f]\{6\}' $game/*.c | cut -c11- | sort -u)}
if [ -z "$entries" ]; then fail "no lifted routines"; fi
routes=${ROUTES:-$(find research/m3.1b-routes -name '*.txt' | sed 's:.*/::; s/\.txt$//' | grep -v '^2p-souther-fault$' | sort)}

core=${CORE:-}
if [ -z "$core" ]; then
    ./invenv.sh python -m tools.pack.pack_sor1 "$out/packs" --rom "$rom" > "$out/pack.out"
    core="$out/packs/SOR1/CORE.PAK"
fi

# --- captures: one replay a route ---
: > "$out/capture.names"
for e in $entries; do
    if [ ! -f "$specs/$e.c" ]; then
        fail "$e FAIL: no spec $specs/$e.c"
        continue
    fi
    flag "$e" whole-game && continue
    at=$(spec "$e" capture-at | tr -d '$')
    echo "${at:-$e}" >> "$out/capture.names"
done
sort -u "$out/capture.names" > "$out/capture.list"
clang -std=c11 -Wall -Wextra -Werror -O2 -I$m -DMDRT_TRACE_HOOK $m/capture_set.c $m/m68k.c \
    $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c -o "$out/capture_set"
cat > "$out/capture_route.sh" <<'EOF'
#!/bin/sh
# ROUTE: capture every entry of capture.list on it, or take it from the cache.
set -eu
script=research/m3.1b-routes/$1.txt
. tools/decomp/sor1_routes.sh
dir=$OUT/caps/$1
rm -rf "${dir:?}"
mkdir -p "$dir"
if [ -n "${CAPS_CACHE:-}" ]; then
    key=$(cat "$OUT/ref.hash" "$OUT/capture.list" "$script" tools/decomp/sor1_routes.sh "$0" | shasum -a 256 | cut -c1-32)-$1
    if [ -f "$CAPS_CACHE/$key/done" ]; then
        cp "$CAPS_CACHE/$key"/* "$dir/"
        exit 0
    fi
fi
"$OUT/capture_set" "$OUT/capture.list" "$MAX" "$dir" --no-ppm $(sor1_hold "$1") --lag-free --timing exact \
    --script "$script" "$(sor1_console "$1")" "$ROM" "$dir/run" > "$dir/log" 2> "$dir/err"
: > "$dir/done"
if [ -n "${CAPS_CACHE:-}" ]; then
    mkdir -p "$CAPS_CACHE/$key"
    for f in "$dir"/*.caps "$dir/log"; do
        [ ! -f "$f" ] || cp "$f" "$CAPS_CACHE/$key/"
    done
    : > "$CAPS_CACHE/$key/done"
fi
EOF
{ cat $m/*.c $m/*.h "$rom" | shasum -a 256; echo "$max"; } > "$out/ref.hash"
export OUT="$out" MAX="$max" ROM="$rom"
# shellcheck disable=SC2086
printf '%s\n' $routes | xargs -P "$jobs" -n 1 sh "$out/capture_route.sh" || true
for r in $routes; do
    [ -f "$out/caps/$r/done" ] || fail "route $r FAIL: no captures: $(tail -n 1 "$out/caps/$r/err" 2> /dev/null)"
done

# --- replays ---
sources="tests/parity/sor2_parity.c tests/parity/sor2_boundary.c $(ls $specs/*.c $game/*.c | tr '\n' ' ')
    src/common/sat_spak.c src/common/sat_crc32.c src/common/sor_game_mem.c $m/replay_run.c $m/m68k.c"
compile() { # SOURCE OBJECT [clang flags]
    c_src=$1 c_obj=$2
    shift 2
    clang -std=c11 -Wall -Wextra -Werror -include tests/parity/sor1_parity_names.h -I$m -Isrc/common \
        -I$game -Itests/parity -DSOR_GAME_ID=1 -DREPLAY_NO_MAIN -DREPLAY_NO_AOT -DSOR1_CHECK_ALIGN "$@" \
        -c "$c_src" -o "$c_obj"
}
object() { printf '%s' "$1" | tr '/' '_'; } # the object's name for a source
objects() { # DIR [clang flags]: compile every source, JOBS at a time
    o_dir=$1
    shift
    mkdir -p "$o_dir"
    n=0
    pids=
    for c in $sources; do
        compile "$c" "$o_dir/$(object "$c").o" "$@" &
        pids="$pids $!"
        n=$((n + 1))
        if [ "$n" -ge "$jobs" ]; then
            for p in $pids; do wait "$p"; done
            n=0
            pids=
        fi
    done
    for p in $pids; do wait "$p"; done
}
sanitize="-fsanitize=address,undefined -fno-sanitize-recover=undefined"
# shellcheck disable=SC2086
objects "$out/san" -O1 -g $sanitize
# shellcheck disable=SC2086
clang $sanitize "$out"/san/*.o -o "$out/sor1_parity"
# Mutants: only the mutated source is compiled again. Warnings are not errors
# there: a mutant may leave a parameter unused.
objects "$out/plain" -O2 -Wno-error

# A mutant that loops forever is stopped (and so caught) by a CPU time limit.
mutant_run() { (ulimit -t 120; "$work/mutant" "$rom" "$core" "$@") > /dev/null 2>&1; }

native=${NATIVE_RUN:-$out/native/native_run.txt}
if [ -z "${NATIVE_RUN:-}" ]; then
    for e in $entries; do
        [ -f "$specs/$e.c" ] && flag "$e" whole-game || continue
        CORE="$core" MODE=native tests/parity/sor1_native_run.sh "$out/native" > /dev/null || true
        break
    done
fi

native_verdict() { # what is wrong with the native run's report; nothing when it passes
    [ -f "$native" ] || { echo "no report"; return 0; }
    [ "$(tail -n 1 "$native")" = "native run: PASS" ] || { echo "its last line is not a PASS"; return 0; }
    [ "$(head -n 1 "$native")" = "$(sor1_native_source)" ] || { echo "it is of another source"; return 0; }
    for r in $(sor1_routes); do
        grep -q "^$r: native run pass" "$native" || { echo "route $r is not in it"; return 0; }
    done
}

check_entry() { # ENTRY: its lines go to $report; $ok is 0 after a failure
    e=$1
    if flag "$e" whole-game; then
        verdict=$(native_verdict)
        if [ -z "$verdict" ]; then
            say "$e plain pass: the whole-game native run passes ($native)"
        else
            fail "$e FAIL: the whole-game native run does not pass: $verdict ($native)"
        fi
        return 0
    fi
    at=$(spec "$e" capture-at | tr -d '$')
    at=${at:-$e}
    caps="$out/$e.caps"
    : > "$caps"
    from=
    for r in $routes; do
        [ -f "$out/caps/$r/$at.caps" ] || continue
        cat "$out/caps/$r/$at.caps" >> "$caps"
        from="$from $r"
    done
    if [ ! -s "$caps" ]; then
        fail "$e FAIL: no route calls $at"
        rm -f "$caps"
        return 0
    fi
    opts=--device-reads
    [ "$at" = "$e" ] || opts="$opts --as $e"
    if flag "$e" unreplayable; then opts="$opts --allow-unreplayable"; fi
    if flag "$e" through-waits; then opts="$opts --through-waits"; fi
    if flag "$e" interrupt; then opts="$opts --interrupt"; fi
    while read -r dead; do [ -z "$dead" ] || opts="$opts --dead $dead"; done <<EOF_DEAD
$(spec "$e" dead | tr -d '$')
EOF_DEAD
    good=1
    r=pass
    # shellcheck disable=SC2086
    "$out/sor1_parity" "$rom" "$core" "$caps" $opts > "$out/$e.txt" 2> "$out/$e.err" || { r=FAIL; good=0; }
    say "$e plain $r: $(tail -n 1 "$out/$e.txt") [$from ]"
    spec "$e" sweep > "$out/$e.sweeps"
    while read -r sweep; do
        r=pass
        # shellcheck disable=SC2086
        "$out/sor1_parity" "$rom" "$core" "$caps" $opts --spread 128 --sweep $sweep > "$out/$e.sweep.txt" \
            2>> "$out/$e.err" || { r=FAIL; good=0; }
        say "$e sweep [$sweep] $r: $(tail -n 1 "$out/$e.sweep.txt")"
    done < "$out/$e.sweeps"
    if [ "$good" = 0 ]; then
        # A mutant would fail the same replay too and count as rejected.
        fail "$e mutants not run: a replay fails"
        grep -m 3 -E 'ERROR|SUMMARY|#[0-9] ' "$out/$e.err" | sed "s/^/$e   /" >> "$report" || true
        rm -f "$caps"
        return 0
    fi
    src=$(grep -l "@routine \$$e" $game/*.c || true)
    spec "$e" mutant > "$out/$e.mutants"
    [ -n "$src" ] || fail "$e FAIL: no source tagged @routine \$$e"
    [ -s "$out/$e.mutants" ] || fail "$e FAIL: no @mutant"
    while read -r expr; do
        [ -n "$src" ] || break
        sed "$expr" "$src" > "$work/mutant.c"
        if cmp -s "$work/mutant.c" "$src"; then
            fail "$e mutant [$expr] FAIL: the expression changed nothing"
            continue
        fi
        if ! compile "$work/mutant.c" "$work/mutant.o" -O2 -Wno-error 2> "$work/mutant.err" ||
            ! clang "$work/mutant.o" $(ls "$out"/plain/*.o | grep -v "/$(object "$src").o\$") \
                -o "$work/mutant" 2>> "$work/mutant.err"; then
            fail "$e mutant [$expr] FAIL: does not compile ($(grep -m 1 error: "$work/mutant.err"))"
            continue
        fi
        caught=0
        # shellcheck disable=SC2086
        mutant_run "$caps" $opts || caught=1
        while read -r sweep; do
            [ "$caught" = 0 ] || break
            # shellcheck disable=SC2086
            mutant_run "$caps" $opts --spread 128 --sweep $sweep || caught=1
        done < "$out/$e.sweeps"
        if [ "$caught" = 1 ]; then say "$e mutant [$expr] rejected"; else fail "$e mutant [$expr] NOT REJECTED"; fi
    done < "$out/$e.mutants"
    rm -f "$caps"
}

# JOBS workers go through the list; the one that makes an entry's folder checks it.
worker() {
    for entry in $entries; do
        [ -f "$specs/$entry.c" ] || continue
        work=$out/work/$entry
        mkdir "$work" 2> /dev/null || continue
        report=$work/report
        : > "$report"
        ok=1
        check_entry "$entry"
        rm -f "$work"/mutant*
        echo "$ok" > "$work/ok"
    done
}
mkdir -p "$out/work"
pids=
n=0
while [ "$n" -lt "$jobs" ]; do
    worker &
    pids="$pids $!"
    n=$((n + 1))
done
for p in $pids; do wait "$p" || fail "a worker FAIL: it stopped early"; done
for e in $entries; do
    [ -f "$specs/$e.c" ] || continue
    [ ! -f "$out/work/$e/report" ] || cat "$out/work/$e/report" >> "$report"
    case "$(cat "$out/work/$e/ok" 2> /dev/null)" in
        1) ;;
        0) ok=0 ;;
        *) fail "$e FAIL: its check did not finish" ;;
    esac
done
rm -rf "${out:?}/san" "${out:?}/plain" "${out:?}/work"
rm -rf "${out:?}/caps"
if [ "$ok" = 1 ]; then say "parity: PASS"; else say "parity: FAIL"; fi
cat "$report"
[ "$ok" = 1 ]
