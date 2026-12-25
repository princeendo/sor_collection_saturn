#!/bin/sh
# The host whole-game run of SoR1's lifted code against the lag-free reference,
# tick by tick (tests/parity/sor1_native_run.c says what is compared). Needs the
# cartridge.
#
# Usage: tests/parity/sor1_native_run.sh OUT_DIR
#   MODE    native (default), or reference: only check that the reference is at a
#           frame wait on every tick, which the comparison rests on
#   ROUTES  only these routes; default all of tools/decomp/sor1_routes.sh
#   ROUTE_DIR  their input scripts; default research/m3.1b-routes
#   CONSOLE ntsc-u or ntsc-j for every route; default each route's own
#   ROM     default local/inputs/streets-of-rage-world.gen
#   CORE    a CORE.PAK built before, beside its PLAYERS.PAK and ART.PAK
#   JOBS    routes at once (default 4)
#   PICTURES  N: also draw the Saturn's picture on every Nth tick, in Smooth and in Original,
#           and compare it with md_render's (sor1_pictures.h); a renderer that forgets plane
#           A's priority must then be rejected
#   COVERAGE  a file: which lines of the lifted code ran, counted over all routes
#           (llvm-cov's text), written there
#   MUTANT_ENTRY  the routine of the game-code fault below; default 0085A2
# Writes OUT_DIR/native_run.txt; its last line is "native run: PASS" or
# "native run: FAIL" ("reference: ..." in that mode). Exit 0 only on PASS.
#
# Native mode then replays the first route with a planted fault: one bit of work RAM
# and one of VRAM flipped at tick 2000, the first player's buttons let go from that tick,
# and one wrong line in a hot lifted routine (the first @mutant of
# tests/parity/sor1/$MUTANT_ENTRY.c). Each must be rejected by the comparison, the bits
# at that tick, or the run is a FAIL: so it is when the first route presses no button of the
# first player after that tick (attract, jp-attract).
#
# The report's first line names the source it was built from (sor1_native_source), and
# CONSOLE and the scripts of ROUTE_DIR if either is set.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
cd "$repo_dir"
# shellcheck source=tools/decomp/sor1_routes.sh
. tools/decomp/sor1_routes.sh
m=tools/host_ref/mdrt
mode=${MODE:-native}
case $mode in
    native) label="native run" only= ;;
    reference) label=reference only=--reference-only ;;
    *) echo "MODE is native or reference" >&2; exit 2 ;;
esac
report="$out/native_run.txt"
source=$(sor1_native_source)
if [ -n "${CONSOLE:-}${ROUTE_DIR:-}" ]; then # sor1_parity.sh must not take these for the routes as recorded
    source="$source, console ${CONSOLE:-own}, routes $(cat "${ROUTE_DIR:-research/m3.1b-routes}"/*.txt | shasum -a 256 | cut -c 1-64)"
fi
echo "$source" > "$report" # before the build: an old report must not outlive a failed one
core=${CORE:-}
if [ -z "$core" ]; then
    ./invenv.sh python -m tools.pack.pack_sor1 "$out/packs" --rom "$rom" > "$out/pack.out"
    core="$out/packs/SOR1/CORE.PAK"
fi
# UBSan costs little beside the interpreter; the parity harness has ASan.
build() { # OUT GAME_SOURCE...
    b_out=$1
    shift
    clang -std=c11 -Wall -Wextra -Werror -Wno-unknown-attributes -O2 -fsanitize=undefined -fno-sanitize-recover=undefined \
        ${COVERAGE:+-fprofile-instr-generate -fcoverage-mapping} -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -DSOR_GAME_ID=1 -DSOR1_RENDER -DSOR1_CHECK_ALIGN \
        -I$m -Isrc/common -Isrc/sor1/game -Isrc/sor2/render -Itests/parity/host_yaul \
        tests/parity/sor1_native_run.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
        "$@" src/sor2/render/sor2_vdp_port.c src/common/sat_spak.c src/common/sat_crc32.c \
        src/common/sor_game_mem.c src/common/sor_fiber.c src/common/sor_fiber_host.c -o "$b_out"
}
build "$out/sor1_native_run" src/sor1/game/*.c
export LLVM_PROFILE_FILE="$out/%m.profraw" # runs add to it; only a COVERAGE build writes it
rm -f "$out"/*.profraw

cat > "$out/route.sh" <<'EOF'
#!/bin/sh
# ROUTE [NAME BINARY [options]]: OUT/NAME.out, and OUT/NAME.ok on a pass
. tools/decomp/sor1_routes.sh
route=$1 name=${2:-$1} bin=${3:-"$OUT/sor1_native_run"}
shift "$(($# < 3 ? $# : 3))"
rm -rf "${OUT:?}/run-$name" "$OUT/$name.ok"
ulimit -t 3600 # native code that never yields
# shellcheck disable=SC2046
"$bin" "$ROM" "$CORE" "$ROUTE_DIR/$route.txt" "${CONSOLE:-$(sor1_console "$route")}" "$OUT/run-$name" \
    $(sor1_hold "$route") $ONLY ${PICTURES:+--pictures "$PICTURES"} "$@" > "$OUT/$name.out" 2>&1 && : > "$OUT/$name.ok"
rm -rf "${OUT:?}/run-$name"
EOF
routes=${ROUTES:-$(sor1_routes)}
for r in $routes; do rm -f "$out/$r.ok"; done
export OUT="$out" ROM="$rom" CORE="$core" ONLY="$only" ROUTE_DIR="${ROUTE_DIR:-research/m3.1b-routes}"
# shellcheck disable=SC2086
printf '%s\n' $routes | xargs -P "${JOBS:-4}" -n 1 sh "$out/route.sh" || true

if [ -n "${COVERAGE:-}" ]; then # before the faults below, which must not count
    xcrun llvm-profdata merge "$out"/*.profraw -o "$out/cov.profdata"
    xcrun llvm-cov show "$out/sor1_native_run" -instr-profile="$out/cov.profdata" src/sor1/game > "$COVERAGE"
fi
ok=1
for r in $routes; do
    [ -f "$out/$r.ok" ] || ok=0
    { echo "$r: $(tail -n 1 "$out/$r.out")"; grep -E '^(tick|pictures:|audit:)' "$out/$r.out" | sed 's/^/  /' || true; } >> "$report"
done

fault() { # NAME BINARY PATTERN [options]: the first route must fail with a line that matches
    f_name=$1 f_bin=$2 f_want=$3
    shift 3
    # shellcheck disable=SC2086
    sh "$out/route.sh" "$(printf '%s\n' $routes | head -n 1)" "$f_name" "$f_bin" "$@" || true
    if [ ! -f "$out/$f_name.ok" ] && grep -q "$f_want" "$out/$f_name.out"; then
        echo "$f_name rejected: $(grep "$f_want" "$out/$f_name.out")" >> "$report"
    else
        ok=0
        echo "$f_name NOT REJECTED: $(tail -n 1 "$out/$f_name.out")" >> "$report"
    fi
}
if [ "$mode" = native ]; then
    fault fault-wram "$out/sor1_native_run" '^tick 2000: 1 work RAM and 0 VDP bytes' --plant-wram 2000
    fault fault-vdp "$out/sor1_native_run" '^tick 2000: 0 work RAM and 1 VDP bytes' --plant-vdp 2000
    fault fault-idle "$out/sor1_native_run" '^tick [0-9]\{4,\}: [0-9]* work RAM and [0-9]* VDP bytes' --plant-idle 2000
    entry=${MUTANT_ENTRY:-0085A2}
    expr=$(sed -n 's/^ \* @mutant //p' "tests/parity/sor1/$entry.c" | head -n 1)
    src=$(grep -l "@routine \$$entry" src/sor1/game/*.c)
    sed "$expr" "$src" > "$out/mutant.c"
    if cmp -s "$out/mutant.c" "$src"; then
        echo "\$$entry: the mutant changes nothing" >&2
        exit 1
    fi
    # shellcheck disable=SC2046,SC2010
    build "$out/mutant" $(ls src/sor1/game/*.c | grep -vxF "$src") "$out/mutant.c"
    if [ -n "${PICTURES:-}" ]; then
        build "$out/mutant-picture" -DSOR2_RND_MUTANT=1 -Wno-unused-function src/sor1/game/*.c
        fault fault-picture "$out/mutant-picture" '^tick [0-9]*: [0-9]* dots of the Smooth picture'
        rm -f "$out/mutant-picture"
    fi
    fault fault-code "$out/mutant" '^tick [0-9]*: [0-9]* work RAM and [0-9]* VDP bytes'
    rm -f "$out/mutant" "$out/mutant.c"
fi
if [ "$ok" = 1 ]; then echo "$label: PASS" >> "$report"; else echo "$label: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
