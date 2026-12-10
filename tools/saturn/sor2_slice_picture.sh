#!/bin/sh
# Picture check of the M2.2b slice SOR2.BIN against the host reference at one
# tick, from a SOR2_STOP_TICK=T build with SOR2_ROUTE (build_collection.sh).
#
# Usage: tools/saturn/sor2_slice_picture.sh BUILD_DIR ROUTE T OUT_DIR [SECONDS]
#
# 1. The host's picture of tick T: run_mdrt --lag-free --timing exact
#    --ppm-all-sprites on ROUTE cut to T ticks (OUT_DIR/host-T.ppm). The
#    Saturn draws every sprite (no 20-a-line limit), hence all sprites.
# 2. The slice, unattended and muted (FAST=1, no capture, -autosave 1, full
#    SH-2 cache, no cartridge unless SS_CART=extram4) for at most SECONDS emulated seconds (default
#    60): it holds at frame T, and Mednafen saves a state on exit. A build
#    with SOR2_END_MARK=1 ends as soon as it holds (sor2_slice_run.sh).
#    CACHE=default runs both steps in Mednafen's default cache mode.
# 3. A second run resumes from that state and records one wall second
#    (sound off); its last frame is the held picture (OUT_DIR/saturn-T.png),
#    compared with the host's as 5-bit levels at offset 0,8
#    (picture_compare.py; diff-T.png if any pixel differs).
# START_STAGE=n starts the host's game at stage n (run_mdrt --start-stage),
# for a build made with START_STAGE=n (M2.3-user).
# HOLD_LIFE=1 holds both players' life on the host too, for a build made
# with SOR2_HOLD_LIFE=1 (without it the route's state differs by tick 9005).
# ROM and REGION (default the USA cartridge, ntsc-u) pick the host's
# cartridge and console, for a JP/EU edition build (SOR2_EDITION).
# ORIGINAL=1 draws the host picture with the Genesis's line limits, for a
# build made with SOR2_SPRITE_MODE=1 (Display: Original).
# Prints the probe summary and "mismatched N of 71680". Exit 1 when the
# run did not reach T or a pixel differs. Never a whole-route recording.
set -eu

if [ "$#" -lt 4 ]; then
    printf 'Usage: %s BUILD_DIR ROUTE T OUT_DIR [SECONDS]\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
build_dir=$(CDPATH='' cd -- "$1" && pwd)
route=$2
tick=$3
mkdir -p "$4"
out=$(CDPATH='' cd -- "$4" && pwd)
seconds=${5:-60}
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
cd "$repo_dir"

# 1. The host picture.
mdrt=$out/run_mdrt
if [ ! -x "$mdrt" ]; then
    clang -std=c11 -O2 -Itools/host_ref/mdrt tools/host_ref/mdrt/run_mdrt.c tools/host_ref/mdrt/m68k.c \
        tools/host_ref/mdrt/md_bus.c tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c \
        tools/host_ref/mdrt/md_dac.c -o "$mdrt"
fi
./invenv.sh python -c "
import sys
from pathlib import Path
from tools.saturn.pad_script import parse
from tools.decomp.sor2_m22b import cut_script
Path(sys.argv[2]).write_text(cut_script(parse(Path(sys.argv[1]).read_text()), int(sys.argv[3])))
" "$route" "$out/route-$tick.txt" "$tick"
rm -rf "$out/host-run"
all_sprites=--ppm-all-sprites
[ -z "${ORIGINAL-}" ] || all_sprites=
# shellcheck disable=SC2086
"$mdrt" --lag-free --timing exact ${HOLD_LIFE:+--hold-life} ${START_STAGE:+--start-stage "$START_STAGE"} $all_sprites --ppm-every "$tick" --script "$out/route-$tick.txt" \
    "${REGION:-ntsc-u}" "$rom" "$out/host-run" > /dev/null
mv "$out/host-run/frame-$(printf '%06d' "$tick").ppm" "$out/host-$tick.ppm"
rm -rf "$out/host-run" "$out/route-$tick.txt"

# 2. The slice to its stop tick (sor2_slice_run.sh: probe, frame log, work RAM).
run=$out/run-$tick
tools/saturn/sor2_slice_run.sh "$build_dir" "$run" "$seconds" | head -n 4
cat "$run/end.txt"
if [ ! -f "$run/wram.bin" ]; then
    echo "the slice did not hold at tick $tick" >&2
    exit 1
fi

# 3. One second from the saved state, recorded.
cue=$(ls "$build_dir"/satiator/*.cue)
rm -f "$run/mednafen.lck"
cem="-ss.dbg_cem full"
[ "${CACHE:-full}" = full ] || cem=
# shellcheck disable=SC2086
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen $cem -ss.cart "${SS_CART:-none}" -autosave 1 \
    -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 -qtrecord "$run/capture.mov" "$cue" >> "$run/mednafen.log" 2>&1 &
pid=$!
sleep 1
kill -INT "$pid"
wait "$pid" || true
# Mednafen records the 320-dot picture as 10,560 x 480: 330 dots of 32
# units by 240 lines of 2 (EXP-0097).
ffmpeg -nostdin -loglevel error -y -sseof -0.2 -i "$run/capture.mov" -frames:v 1 \
    -vf "scale=330:240:flags=neighbor,crop=320:240:5:0" -pix_fmt rgb24 "$out/saturn-$tick.ppm"
rm -f "$run/capture.mov"
./invenv.sh python -c "
import sys
from pathlib import Path
from tools.saturn.picture_compare import compare, diff_image
from tools.saturn.ppm_tools import read_ppm, write_png
out, t = Path(sys.argv[1]), sys.argv[2]
host, sat = read_ppm(out / f'host-{t}.ppm'), read_ppm(out / f'saturn-{t}.ppm')
n = compare(host, sat, (0, 8))
write_png(out / f'saturn-{t}.png', sat[0], sat[1], sat[2])
write_png(out / f'host-{t}.png', host[0], host[1], host[2])
if n:
    write_png(out / f'diff-{t}.png', host[0], host[1], diff_image(host, sat, (0, 8)))
print(f'tick {t}: mismatched {n} of {host[0] * host[1]}')
sys.exit(1 if n else 0)
" "$out" "$tick"
