#!/bin/sh
# EXP-0061: play EXP-0057's route in the instrumented reference core and in
# a host mdrt runner built from the working tree, then compare the Z80 sample
# driver's mailbox (compare.py).
#
# Usage: research/experiments/EXP-0061/run.sh SCRATCH [ref]
# SCRATCH must hold gpgx/ (a copy of the reference core patched with
# instrument.py and built with make -f Makefile.libretro). With "ref" the
# reference run is (re)made; otherwise only the mdrt run and the comparison.
# Extra run_mdrt options may be given in MDRT_FLAGS (e.g. "--natives sor2"
# with MDRT_CFLAGS="-DMDRT_NATIVE_SOR2" and MDRT_SRCS="src/native/sor2/*.c").
set -eu
repo=$(CDPATH='' cd -- "$(dirname -- "$0")/../../.." && pwd)
S=$1
exp="$repo/research/experiments/EXP-0061"
rom="$repo/local/inputs/streets-of-rage-2-usa.md"
route=$(cat "$repo/research/experiments/EXP-0057/route.txt")
cd "$repo"
if [ "${2-}" = ref ]; then
    rm -rf "$S/ref" "$S/ref.fifo"
    mkfifo "$S/ref.fifo"
    python3 "$exp/wram_pick.py" "$S/ref.fifo" "$S/ref_wram.txt" &
    pid=$!
    # shellcheck disable=SC2086
    MDRT_SND_FILE="$S/ref_snd.log" DYLD_LIBRARY_PATH="$S/gpgx" "$repo/local/genesis/step_core" \
        --wram-trace "$S/ref.fifo" ntsc-u "$rom" "$S/ref" $route
    wait "$pid"
    rm -rf "$S/ref" "$S/ref.fifo"
fi
# The runner is built from a copy of src/mdrt whose DAC model logs its $1FF6 changes.
rm -rf "$S/mdrt_src"
mkdir -p "$S/mdrt_src"
cp src/mdrt/*.c src/mdrt/*.h "$S/mdrt_src/"
"$repo/invenv.sh" python "$exp/instrument.py" mdrt "$S/mdrt_src"
m="$S/mdrt_src"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -I"$m" ${MDRT_CFLAGS-} tools/mdrt/run_mdrt.c \
    "$m/m68k.c" "$m/md_bus.c" "$m/md_vdp.c" "$m/md_render.c" "$m/md_dac.c" \
    ${MDRT_SRCS-} -o "$S/interp"
rm -rf "$S/m" "$S/m.fifo"
mkfifo "$S/m.fifo"
python3 "$exp/wram_pick.py" "$S/m.fifo" "$S/m_wram.txt" &
pid=$!
# shellcheck disable=SC2086
"$S/interp" ${MDRT_FLAGS-} --no-ppm --bus-log "$S/m_bus.log" --bus-log-frames 1 20000 \
    --dac-log "$S/m_dac.log" --wram-trace "$S/m.fifo" ntsc-u "$rom" "$S/m" $route \
    2> "$S/m_flag.log"
wait "$pid"
rm -rf "$S/m" "$S/m.fifo"
"$repo/invenv.sh" python "$exp/compare.py" --ref-snd "$S/ref_snd.log" --ref-wram "$S/ref_wram.txt" \
    --mdrt-bus "$S/m_bus.log" --mdrt-wram "$S/m_wram.txt" --mdrt-dac "$S/m_dac.log" \
    --mdrt-flag "$S/m_flag.log"
