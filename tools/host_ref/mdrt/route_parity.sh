#!/bin/sh
# Host parity gate for the SoR1 USA route (EXP-0025): build the interpreter
# and the translated-code runner from the working tree, play the 1,920-frame
# route, and print digests of the per-frame CPU trace, the per-frame work RAM
# trace and the checkpoint PPMs. With a REFERENCE file (a previous run's
# output), exit nonzero unless every digest matches it.
#
# TIMING (exact, bulk or transfer; default exact) selects the 68000 timing mode.
# Transfer builds also link the ROM's static test point table, generated
# here with the translator's profile (tools.host_ref.m68k.test_points, EXP-0035).
#
# --combat plays the 2,580-frame combat route (EXP-0026); --heavy plays the
# 5,400-frame heavy route (EXP-0038's route cut at frame 5400: the combat
# route, then the fight at the L'Devo bar and the police special), the route
# of BENCH_HEAVY=1 benchmark images.
#
# Usage: tools/host_ref/mdrt/route_parity.sh [--combat | --heavy] OUT_DIR [REFERENCE]
set -eu

combat=0
heavy=0
if [ "${1-}" = "--combat" ]; then
    combat=1
    shift
elif [ "${1-}" = "--heavy" ]; then
    combat=1
    heavy=1
    shift
fi

if [ "$#" -lt 1 ]; then
    printf 'Usage: %s [--combat | --heavy] OUT_DIR [REFERENCE]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
mkdir -p "$1"
out_dir=$(CDPATH='' cd -- "$1" && pwd)
reference=${2-}
rom="$repo_dir/local/inputs/streets-of-rage-world.gen"
route="360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- 60:R 60:- 90:R 60:-"
if [ "$combat" = 1 ]; then
    route="$route 180:R 120:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB"
fi
if [ "$heavy" = 1 ]; then
    # One mash is 80 frames: left, B three times, right, B three times.
    mash="4:L 6:B 6:- 6:B 6:- 6:B 6:- 4:R 6:B 6:- 6:B 6:- 6:B 6:-"
    mashes() {
        i=0
        while [ "$i" -lt "$1" ]; do
            printf '%s ' "$mash"
            i=$((i + 1))
        done
    }
    # Frames 2581-5400: mash x5, walk to the bar, mash x18, the special,
    # mash x8 and the first half of a ninth (40 frames).
    route="$route $(mashes 5)240:R $(mashes 18)12:A 48:- $(mashes 8)4:L 6:B 6:- 6:B 6:- 6:B 6:-"
fi
srcs="tools/host_ref/mdrt/run_mdrt.c tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c"
timing=${TIMING:-exact}
# MDRT_IRQ_LOST: translated code reports which instruction raised an
# interrupt request, so irq_lost compares between the two builds.
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt -DMDRT_IRQ_LOST"

cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.host_ref.m68k.aot_recomp "$rom" "$out_dir/aot_gen.c" \
    --max-insns "${AOT_MAX_INSNS:-6000}" --profile tools/host_ref/m68k/profiles/sor1_aot_profile.txt \
    --timing "$timing" >/dev/null
if [ "$timing" = transfer ]; then
    "$repo_dir/invenv.sh" python -m tools.host_ref.m68k.test_points "$rom" \
        --profile tools/host_ref/m68k/profiles/sor1_aot_profile.txt > "$out_dir/test_points.c"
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
    # shellcheck disable=SC2086
    "$out_dir/$kind" --timing "$timing" --cpu-trace --wram-trace "$out_dir/$kind.wram" ntsc-u "$rom" \
        "$out_dir/$kind-run" $route > "$out_dir/$kind.out" 2> "$out_dir/$kind.cpu"
    {
        printf '%s summary %s\n' "$kind" "$(cat "$out_dir/$kind.out")"
        printf '%s cpu %s\n' "$kind" "$(shasum -a 256 < "$out_dir/$kind.cpu" | cut -d' ' -f1)"
        printf '%s wram %s\n' "$kind" "$(shasum -a 256 < "$out_dir/$kind.wram" | cut -d' ' -f1)"
        printf '%s ppm %s\n' "$kind" \
            "$(cat "$out_dir/$kind-run"/frame-*.ppm | shasum -a 256 | cut -d' ' -f1)"
    } >> "$out_dir/digests.txt"
    rm -f "$out_dir/$kind.wram"
done
cat "$out_dir/digests.txt"

status=0
# lateness_max is complete only in the interpreter build, and held (the
# instructions held at a test point after translated code ran) only in the
# translated build: neither is compared.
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
exit "$status"
