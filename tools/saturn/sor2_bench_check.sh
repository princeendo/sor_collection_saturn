#!/bin/sh
# Work RAM check tables for the second game's route benchmark (EXP-0048):
# translate the cartridge as saturn/port/build.sh does for GAME=sor2, build
# the host's translated-code runner (as tools/mdrt/sor2_parity.sh does), play
# EXP-0042's route cut at frame 9,000 with --wram-trace, and write the checks
# with tools.saturn.bench_check.
#
# TIMING (exact, bulk or transfer; default transfer) and NATIVES=1 (the
# runner built with src/native/sor2 and played with --natives sor2, the code
# translated with --natives) select the configuration; the table goes to
# saturn/port/bench_check_sor2_<timing>[_natives].inc, the name build.sh
# looks for. AOT_MAX_INSNS (default 6000) is the host translation budget;
# translated code ends every run as the interpreter does, so the table does
# not depend on it (the images use 9,000: EXP-0066, sor2_parity.sh).
#
# Needs the cartridge. Usage: tools/saturn/sor2_bench_check.sh WORK_DIR
# (WORK_DIR is made; its 590 MB trace is deleted after use.)
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s WORK_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out_dir=$(CDPATH='' cd -- "$1" && pwd)
rom="$repo_dir/local/inputs/streets-of-rage-2-usa.md"
profile=saturn/port/sor2_aot_profile.txt
timing=${TIMING:-transfer}
natives=${NATIVES:-0}
# EXP-0042's route (sor2_parity.sh), cut at frame 9,000: 1,860 frames of boot
# and menus, eleven 620-frame blocks, and the first 320 frames of the twelfth.
block="200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B"
block="$block 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R"
route="300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S 200:- 12:S 300:- 12:S"
i=0
while [ "$i" -lt 11 ]; do
    route="$route $block"
    i=$((i + 1))
done
route="$route 200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R"

srcs="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT"
aot_flags=""
run_flags=""
suffix=""
cd "$repo_dir"
if [ "$natives" = 1 ]; then
    profile=saturn/port/sor2_aot_profile_natives.txt
    "$repo_dir/invenv.sh" python -m tools.m68k.native_list src/native/sor2/sor2_natives.c \
        > "$out_dir/natives.txt"
    aot_flags="--natives $out_dir/natives.txt"
    cflags="$cflags -DMDRT_NATIVE_SOR2"
    srcs="$srcs $(ls src/native/sor2/*.c | tr '\n' ' ')"
    run_flags="--natives sor2"
    suffix=_natives
fi
# shellcheck disable=SC2086
"$repo_dir/invenv.sh" python -m tools.m68k.aot_recomp "$rom" "$out_dir/aot_gen.c" \
    --max-insns "${AOT_MAX_INSNS:-6000}" --profile "$profile" --timing "$timing" $aot_flags
if [ "$timing" = transfer ]; then
    "$repo_dir/invenv.sh" python -m tools.m68k.test_points "$rom" \
        --profile "$profile" > "$out_dir/test_points.c"
    cflags="$cflags -DMDRT_TEST_POINTS"
    srcs="$srcs $out_dir/test_points.c"
fi
# shellcheck disable=SC2086
clang $cflags $srcs "$out_dir/aot_gen.c" -o "$out_dir/aot"
rm -rf "$out_dir/run"
# shellcheck disable=SC2086
"$out_dir/aot" $run_flags --timing "$timing" --no-ppm --wram-trace "$out_dir/wram.bin" \
    ntsc-u "$rom" "$out_dir/run" $route > "$out_dir/summary.txt"
cat "$out_dir/summary.txt"
shasum -a 256 "$out_dir/wram.bin" | cut -d' ' -f1 > "$out_dir/wram.sha"
printf 'trace %s\n' "$(cat "$out_dir/wram.sha")"
inc="saturn/port/bench_check_sor2_$timing$suffix.inc"
"$repo_dir/invenv.sh" python -m tools.saturn.bench_check "$out_dir/wram.bin" > "$inc"
# The image's WRAM line: FNV-1a of the final work RAM.
"$repo_dir/invenv.sh" python -c '
import sys
d = open(sys.argv[1], "rb").read()[-0x10000:]
h = 2166136261
for b in d:
    h = ((h ^ b) * 16777619) & 0xFFFFFFFF
print("final WRAM %08X" % h)' "$out_dir/wram.bin"
rm -f "$out_dir/wram.bin"
printf 'wrote %s\n' "$inc"
