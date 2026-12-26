#!/bin/sh
# Compare the native SOR1.BIN with the host reference at one tick of a recorded route
# (M3.3-slice): the work RAM and the picture; and see that after boot only the music read
# the CD (M3.3-load): no other read, no lookup without a pack, no starve, no CD error.
#
# Usage: AUDIO_DIR=DIR tools/saturn/sor1_slice_check.sh ROUTE TICK OUT_DIR
#   ROUTE      a name in ROUTE_DIR, default research/m3.1b-routes
#   AUDIO_DIR  as build_collection.sh takes it: SOR1/*.PAK and AUDIO/S1_*.ADP
#   ROM        default local/inputs/streets-of-rage-world.gen
#   SS_CART    default none
#   DISPLAY_MODE  smooth (default), or original: chosen on the launch card, so
#              not with a jp- route, START_STAGE, VIDEO_HZ or PAD_PROFILE
#   SAT_SCRIPT=FILE    the Saturn's pads, when they are not the reference's (M3.3-user: X for
#                      B+C, the pause menu for a plain pause); PAD_PROFILE=0 gives it X
#   START_STAGE=n      both games start at stage n, as from the launch card
#   SOR1_SYNTH=1  Synthesized sound from the start; SOR1_SYNTH=card: chosen on the launch card
#              (not with what DISPLAY_MODE=original excludes, nor with it). Streamed counts its songs
#              and Synthesized has none: checked from tick 1,500, by which the
#              title's has begun. A SAT_SCRIPT that changes the mode in the pause menu needs another check
#   KEEP=1     keep the build (350 MB with every song)
#   BUILD=DIR  a build kept from the same route, tick and mode, for the other cart
#
# Builds SOR1.BIN with the route compiled in, held at TICK, and runs it muted with full
# cache emulation (sor2_slice_picture.sh). Left out of the work RAM: the 68000's stack,
# and the queued unpacker's state (D-141). The ticks the reference loses (D-140) are given to the build, as in
# tests/parity/sor1_native_run.c: the game itself never loses one. Writes
# OUT_DIR/{build.log,run.log,late.csv,check.txt}: late.csv has every late frame, its steps and
# the cartridge's own time for the tick (sor1_late.py); the last line of
# check.txt is "slice check: PASS" or "slice check: FAIL", with the number of VDP1 lists dropped
# (the sprites then stay a frame behind for a tick), which does not decide it. Exit 0 only on PASS.
set -eu
[ "$#" -eq 3 ] || { echo "Usage: AUDIO_DIR=DIR $0 ROUTE TICK OUT_DIR" >&2; exit 2; }
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
route=$1 tick=$2
rm -rf "$3"
mkdir -p "$3"
out=$(CDPATH='' cd -- "$3" && pwd)
cd "$repo_dir"
# shellcheck source=tools/decomp/sor1_routes.sh
. tools/decomp/sor1_routes.sh
script=$repo_dir/${ROUTE_DIR:-research/m3.1b-routes}/$route.txt
hold=$(sor1_hold "$route")
ROM=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
REGION=$(sor1_console "$route")
case $REGION in ntsc-j) edition=1 ;; *) edition= ;; esac # a jp- route plays the Japanese edition
export ROM REGION
lost=$(sor1_lost "$route")
case ${DISPLAY_MODE:-smooth} in
    smooth) pad=m33_launch shelf='' original=0 ORIGINAL='' ;;
    original)
        # the 3D shelf's own choices would replace these
        [ -z "$edition${START_STAGE:-}${VIDEO_HZ:-}${PAD_PROFILE:-}" ] || { echo "DISPLAY_MODE=original: not with a jp- route, START_STAGE, VIDEO_HZ or PAD_PROFILE" >&2; exit 2; }
        pad=m33_original shelf=1 original=1 ORIGINAL=1 ;;
    *) echo "DISPLAY_MODE is smooth or original" >&2; exit 2 ;;
esac
export ORIGINAL
if [ "${SOR1_SYNTH:-}" = card ]; then
    [ -z "$edition${START_STAGE:-}${VIDEO_HZ:-}${PAD_PROFILE:-}$shelf" ] || { echo "SOR1_SYNTH=card: not with a jp- route, START_STAGE, VIDEO_HZ, PAD_PROFILE or DISPLAY_MODE=original" >&2; exit 2; }
    pad=m33_synth shelf=1
    unset SOR1_SYNTH # the build must not choose it
    synth=1
else
    synth=${SOR1_SYNTH:+1}
fi
build=${BUILD:-$(SOR1_LOST_TICKS=$lost SOR1_SLICE=1 SOR1_EDITION=$edition SOR2_SLICE=0 PAD_SCRIPT=saturn/disc/gates/$pad.pad PAD_SHELF=$shelf \
    SOR1_ROUTE="${SAT_SCRIPT:-$script}" \
    SOR1_ROUTE_TICKS=$((tick + 10)) SOR1_STOP_TICK="$tick" SOR1_HOLD_LIFE=${hold:+1} SOR1_END_MARK=1 SOR1_LATE_TABLE=2048 \
    sh saturn/disc/build_collection.sh slice 2> "$out/build.log" | tail -n 1)}
picture=0
HOLD_LIFE=${hold:+1} sh tools/saturn/sor2_slice_picture.sh "$build" "$script" "$tick" "$out" $((tick / 60 + 60)) \
    > "$out/run.log" 2>&1 || picture=1
awk -v t="$tick" '{ for (i = 1; i <= NF && n < t; i++) { split($i, a, ":"); k = a[1] + 0
    if (k > t - n) k = t - n; n += k; printf "%d:%s ", k, a[2] } }' "$script" > "$out/cut.txt"
rm -rf "$out/ref"
# shellcheck disable=SC2086
"$out/run_mdrt" $hold ${START_STAGE:+--start-stage "$START_STAGE"} --no-ppm --lag-free --timing exact --wram-final "$out/ref.bin" \
    --timing-stats "$out/ref.time" --frame-lit "$out/ref.lit" --frame-extra "$out/ref.regs" FF00 --script "$out/cut.txt" \
    "$REGION" "$ROM" "$out/ref" > /dev/null
./invenv.sh python - "$out" "$lost" "$original" "$build/SOR1.sym" "${synth:-0}" "$tick" > "$out/check.txt" <<'EOF' || picture=1
import struct
import sys
from pathlib import Path

from tools.saturn import sor1_late
from tools.saturn.sor2_slice_probe import find_probe, read_state

out = Path(sys.argv[1])
ours = next(out.glob("run-*/wram.bin")).read_bytes()
ref = (out / "ref.bin").read_bytes()
skip = [(0xDD10, 0xDD28), (0xF600, 0xF800), (0xFE98, 0xFF00)]
if any(ours[0xDCD0:0xDCD4]) and any(ref[0xDCD0:0xDCD4]):
    skip.append((0xDCD0, 0xDCD4))
bad = [i for i in range(0x10000) if ours[i] != ref[i] and not any(a <= i < b for a, b in skip)]
print(f"work RAM: {len(bad)} bytes differ", *(f"$FF{i:04X}" for i in bad[:16]))
state = read_state(next(out.glob("run-*/mcs/*.mca")))
f = find_probe(state).fields
lost = sys.argv[2]
counts = [f[k] for k in ("res_requests", "res_misses", "audio_starves", "audio_cd_errors")]
print("after boot: {} reads not the music's, {} lookups without a pack, {} starves, {} CD errors;".format(*counts),
      f"at boot {f['res_loads']} packs, {f['res_bytes']} bytes, {f['res_copies']} disc reads counted")
at = next(int(x[0], 16) for x in map(str.split, open(sys.argv[4])) if x[-1].lstrip("_") == "g_sor1_sound_stats")
snd = struct.unpack(">9I", find_probe(state).at(at & 0x0FFFFFFF, 36))
print("sound: {} songs, {} missing, {} samples; {} mode changes, {} failed; the last one's bank CRC"
      " {:08x}, SFX.PAK's {:08x}".format(*snd[:3], *snd[5:]))
synth, tick = sys.argv[5] == "1", int(sys.argv[6])
mode_bad = snd[0] != 0 if synth else snd[0] == 0 and tick >= 1500
print("sound mode:", "Synthesized" if synth else "Streamed", "was wanted" + (", but the songs say otherwise" if mode_bad else ""))
late = sor1_late.write_csv(state, out)
print(f"late with display on: {f['late_display_on']}; every late tick: late.csv, {late} rows")
original = sor1_late.byte_of(state, Path(sys.argv[4]), "_sor2_draw_original")
print("display:", "Original" if original else "Smooth")
torn, blanked = (sor1_late.byte_of(state, Path(sys.argv[4]), f"_s_commits_{k}") for k in ("torn", "blanked"))
print(f"commits past the VBlank: {torn} on the lit screen, {blanked} with the display off")
if lost:
    print("ticks lost as the reference loses them, given to the build:", lost)
sys.exit(bool(bad or mode_bad or torn or any(counts) or snd[1] or snd[6] or f["res_loads"] != 4 or f["res_copies"] == 0 or late != f["late"] or original != int(sys.argv[3])))
EOF
grep -E "^(late commits|busy max|music|tick)|mismatched" "$out/run.log" >> "$out/check.txt" || true
grep -hE "^(VDP1 lists|busiest frame by)" "$out"/run-*/summary.txt >> "$out/check.txt" || true
grep -E "^SOR1" "$build/footprint.txt" >> "$out/check.txt"
[ -n "${KEEP:-}${BUILD:-}" ] || rm -rf "${build:?}"
rm -rf "$out/ref" "$out/run_mdrt" "$out"/ref.time "$out"/ref.lit "$out"/ref.regs
if [ "$picture" = 0 ]; then verdict=PASS; else verdict=FAIL; fi
echo "slice check: $verdict, $(sed -n 's/^VDP1 lists dropped.*: \([0-9]*\)  listed.*/\1/p' "$out/check.txt") VDP1 lists dropped" >> "$out/check.txt"
cat "$out/check.txt"
[ "$picture" = 0 ]
