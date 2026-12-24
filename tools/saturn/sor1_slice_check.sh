#!/bin/sh
# Compare the native SOR1.BIN with the host reference at one tick of a recorded route
# (M3.3-slice): the work RAM and the picture.
#
# Usage: AUDIO_DIR=DIR tools/saturn/sor1_slice_check.sh ROUTE TICK OUT_DIR
#   ROUTE      a name in research/m3.1b-routes
#   AUDIO_DIR  as build_collection.sh takes it: SOR1/*.PAK and AUDIO/S1_*.ADP
#   ROM        default local/inputs/streets-of-rage-world.gen
#   SS_CART    default none
#   KEEP=1     keep the build (350 MB with every song)
#
# Builds SOR1.BIN with the route compiled in, held at TICK, and runs it muted with full
# cache emulation (sor2_slice_picture.sh). Left out of the work RAM: the 68000's stack,
# the queued unpacker's state (D-141) and the sound driver's memory, which the Saturn's
# driver does not keep. Writes OUT_DIR/{build.log,run.log,check.txt}; the last line of
# check.txt is "slice check: PASS" or "slice check: FAIL". Exit 0 only on PASS.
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
script=$repo_dir/research/m3.1b-routes/$route.txt
hold=$(sor1_hold "$route")
ROM=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
REGION=$(sor1_console "$route")
export ROM REGION
build=$(SOR1_SLICE=1 SOR2_SLICE=0 PAD_SCRIPT=saturn/disc/gates/m33_launch.pad SOR1_ROUTE="$script" \
    SOR1_ROUTE_TICKS=$((tick + 10)) SOR1_STOP_TICK="$tick" SOR1_HOLD_LIFE=${hold:+1} SOR1_END_MARK=1 \
    sh saturn/disc/build_collection.sh slice 2> "$out/build.log" | tail -n 1)
picture=0
HOLD_LIFE=${hold:+1} sh tools/saturn/sor2_slice_picture.sh "$build" "$script" "$tick" "$out" $((tick / 60 + 60)) \
    > "$out/run.log" 2>&1 || picture=1
awk -v t="$tick" '{ for (i = 1; i <= NF && n < t; i++) { split($i, a, ":"); k = a[1] + 0
    if (k > t - n) k = t - n; n += k; printf "%d:%s ", k, a[2] } }' "$script" > "$out/cut.txt"
rm -rf "$out/ref"
# shellcheck disable=SC2086
"$out/run_mdrt" $hold --no-ppm --lag-free --timing exact --wram-final "$out/ref.bin" --script "$out/cut.txt" \
    "$REGION" "$ROM" "$out/ref" > /dev/null
./invenv.sh python - "$out" > "$out/check.txt" <<'EOF' || picture=1
import sys
from pathlib import Path

out = Path(sys.argv[1])
ours = next(out.glob("run-*/wram.bin")).read_bytes()
ref = (out / "ref.bin").read_bytes()
skip = [(0xDD10, 0xDD28), (0xF000, 0xF400), (0xF600, 0xF800), (0xFE98, 0xFF00)]
if any(ours[0xDCD0:0xDCD4]) and any(ref[0xDCD0:0xDCD4]):
    skip.append((0xDCD0, 0xDCD4))
bad = [i for i in range(0x10000) if ours[i] != ref[i] and not any(a <= i < b for a, b in skip)]
print(f"work RAM: {len(bad)} bytes differ", *(f"$FF{i:04X}" for i in bad[:16]))
sys.exit(bool(bad))
EOF
grep -E "^(late commits|busy max|music|tick)|mismatched|^VDP1 lists|^busiest frame by" "$out/run.log" >> "$out/check.txt" || true
grep -E "^SOR1" "$build/footprint.txt" >> "$out/check.txt"
[ -n "${KEEP:-}" ] || rm -rf "${build:?}"
rm -rf "$out/ref" "$out/run_mdrt"
if [ "$picture" = 0 ]; then echo "slice check: PASS"; else echo "slice check: FAIL"; fi >> "$out/check.txt"
cat "$out/check.txt"
[ "$picture" = 0 ]
