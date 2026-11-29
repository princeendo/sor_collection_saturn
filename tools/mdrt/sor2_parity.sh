#!/bin/sh
# Host parity gate for the second game (EXP-0047), in the manner of
# route_parity.sh: translate the cartridge with saturn/port/sor2_aot_profile.txt,
# build the interpreter runner and the translated-code runner from the working
# tree, play EXP-0042's 9,300-frame route with each, and print digests of the
# per-frame CPU trace, the per-frame work RAM and the checkpoint pictures.
# Exit nonzero unless the two runs give the same digests (and, with a
# REFERENCE file, a previous run's output, unless every digest matches it).
#
# TIMING (exact, bulk or transfer; default exact) selects the 68000 timing
# mode; transfer builds also link the static test point table generated from
# the same profile (tools.m68k.test_points). AOT_MAX_INSNS (default 6000) is
# the translator's instruction budget; the translator's line and the share of
# the route's executed instructions it covers go to translate.txt (with
# COUNTS, a file of executed-address counts, default
# local/mdrt/sizing/sor2-pcs.txt when present).
#
# NATIVES=1 compiles src/native/sor2 into both runners (-DMDRT_NATIVE_SOR2
# -DNAT_CHECK_ALIGN), plays both with --natives sor2, and translates with
# --natives (the list generated from src/native/sor2/sor2_natives.c by
# tools.m68k.native_list), so translated code calls the native routines
# directly. In exact timing it then also runs tools/mdrt/native_parity.sh
# with the translated runner as its candidate (AOT_C): the translated run
# with natives against the plain interpreter, under that script's rule.
#
# ROUTE_FILE replaces EXP-0042's route with a saved route (spans separated by
# white space), and HOLD_LIFE=1 plays both runs with --hold-life, for the
# whole-game coverage-bot routes (EXP-0067, EXP-0068). AOT_PROFILE replaces
# the default profile. PPM_EVERY=N keeps every Nth frame's picture instead of
# every frame's (a whole-game route at every frame would write about 36 GB).
#
# Needs the cartridge. Usage: tools/mdrt/sor2_parity.sh OUT_DIR [REFERENCE]
set -eu

if [ "$#" -lt 1 ]; then
    printf 'Usage: %s OUT_DIR [REFERENCE]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out_dir=$(CDPATH='' cd -- "$1" && pwd)
reference=${2-}
rom="$repo_dir/local/inputs/streets-of-rage-2-usa.md"
profile=saturn/port/sor2_aot_profile.txt
block="200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B"
block="$block 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R"
route="300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S"
i=0
while [ "$i" -lt 12 ]; do
    route="$route $block"
    i=$((i + 1))
done
if [ -n "${ROUTE_FILE-}" ]; then
    route=$(cat "$ROUTE_FILE")
fi
srcs="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
timing=${TIMING:-exact}
natives=${NATIVES:-0}
counts=${COUNTS:-"$repo_dir/local/mdrt/sizing/sor2-pcs.txt"}
# MDRT_IRQ_LOST: translated code reports which instruction raised an
# interrupt request, so irq_lost compares between the two builds.
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_IRQ_LOST"
aot_flags=""
run_flags=""

cd "$repo_dir"
if [ "$natives" = 1 ]; then
    profile=saturn/port/sor2_aot_profile_natives.txt
    "$repo_dir/invenv.sh" python -m tools.m68k.native_list src/native/sor2/sor2_natives.c \
        > "$out_dir/natives.txt"
    aot_flags="--natives $out_dir/natives.txt"
    cflags="$cflags -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN"
    srcs="$srcs $(ls src/native/sor2/*.c | tr '\n' ' ')"
    run_flags="--natives sor2"
fi
if [ -n "${AOT_PROFILE-}" ]; then
    profile=$AOT_PROFILE
fi
if [ "${HOLD_LIFE:-0}" = 1 ]; then
    run_flags="$run_flags --hold-life"
fi
if [ -n "${PPM_EVERY-}" ]; then
    run_flags="$run_flags --ppm-every $PPM_EVERY"
fi
# NATIVES=1 transfer runs translate with the edge profile, as the Saturn
# image does (EXP-0072): AOT_EDGES names another, or none when empty.
# AOT_HOT_INSNS splits the code as the image does (--hot-insns).
edges=""
if [ "$natives" = 1 ] && [ "$timing" = transfer ]; then
    edges=saturn/port/sor2_aot_edges.txt
fi
edges=${AOT_EDGES-$edges}
if [ -n "$edges" ]; then
    aot_flags="$aot_flags --edges $edges"
fi
if [ -n "${AOT_HOT_INSNS-}" ]; then
    aot_flags="$aot_flags --hot-insns $AOT_HOT_INSNS"
fi
cover=""
if [ -f "$counts" ]; then
    cover="--counts $counts --idle 0x001A4E --idle 0x001A52"
fi
# shellcheck disable=SC2086
"$repo_dir/invenv.sh" python -m tools.m68k.aot_recomp "$rom" "$out_dir/aot_gen.c" \
    --max-insns "${AOT_MAX_INSNS:-6000}" --profile "$profile" \
    --timing "$timing" $aot_flags $cover > "$out_dir/translate.txt"
cat "$out_dir/translate.txt"
if [ "$timing" = transfer ]; then
    "$repo_dir/invenv.sh" python -m tools.m68k.test_points "$rom" \
        --profile "$profile" > "$out_dir/test_points.c"
    cflags="$cflags -DMDRT_TEST_POINTS"
    srcs="$srcs $out_dir/test_points.c"
fi
# shellcheck disable=SC2086
clang $cflags $srcs -o "$out_dir/interp"
# shellcheck disable=SC2086
clang $cflags -DMDRT_ENABLE_AOT $srcs "$out_dir/aot_gen.c" -o "$out_dir/aot"

: > "$out_dir/digests.txt"
for kind in interp aot; do
    rm -rf "$out_dir/$kind-run"
    # The work RAM trace (64 KiB a frame) is hashed as it is written.
    rm -f "$out_dir/$kind.wram"
    mkfifo "$out_dir/$kind.wram"
    shasum -a 256 < "$out_dir/$kind.wram" | cut -d' ' -f1 > "$out_dir/$kind.wram.sha" &
    hash_pid=$!
    # shellcheck disable=SC2086
    "$out_dir/$kind" $run_flags --timing "$timing" --cpu-trace --wram-trace "$out_dir/$kind.wram" \
        ntsc-u "$rom" "$out_dir/$kind-run" $route > "$out_dir/$kind.out" 2> "$out_dir/$kind.cpu"
    wait "$hash_pid"
    rm -f "$out_dir/$kind.wram"
    {
        printf '%s summary %s\n' "$kind" "$(cat "$out_dir/$kind.out")"
        printf '%s cpu %s\n' "$kind" "$(shasum -a 256 < "$out_dir/$kind.cpu" | cut -d' ' -f1)"
        printf '%s wram %s\n' "$kind" "$(cat "$out_dir/$kind.wram.sha")"
        printf '%s ppm %s\n' "$kind" \
            "$(cat "$out_dir/$kind-run"/frame-*.ppm | shasum -a 256 | cut -d' ' -f1)"
    } >> "$out_dir/digests.txt"
done
cat "$out_dir/digests.txt"

status=0
# lateness_max is complete only in the interpreter build, and held only in
# the translated build: neither is compared (as in route_parity.sh).
same() {
    grep "^$1" "$out_dir/digests.txt" | cut -d' ' -f2- | sed 's/, lateness_max=[0-9]*//; s/, held=[0-9]*//'
}
if ! [ "$(same interp)" = "$(same aot)" ]; then
    echo "MISMATCH: interpreter and translated code differ" >&2
    status=1
fi
if [ -n "$reference" ] && ! cmp -s "$reference" "$out_dir/digests.txt"; then
    echo "MISMATCH: digests differ from $reference" >&2
    status=1
fi
[ "$status" -eq 0 ] && echo "PARITY OK"
if [ "$natives" = 1 ] && [ "$timing" = exact ]; then
    echo "translated with natives against the plain interpreter (native_parity.sh):"
    AOT_C="$out_dir/aot_gen.c" "$repo_dir/tools/mdrt/native_parity.sh" "$out_dir/native-parity" || status=1
fi
exit "$status"
