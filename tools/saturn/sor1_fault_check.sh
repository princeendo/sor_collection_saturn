#!/bin/sh
# See that SOR1.BIN stops on its fault screen when a pack is wrong, and that its counters
# see what they count (M3.3-load).
#
# Usage: AUDIO_DIR=DIR tools/saturn/sor1_fault_check.sh CASE OUT_DIR
#   CASE       PACK-missing, PACK-damaged or PACK-large (PACK: CORE, PLAYERS, ART or SFX);
#              read: a pack read at frame 1,000; lookup: an address no pack holds, there;
#              song: the title's song is not on the disc
#   AUDIO_DIR  as build_collection.sh takes it: SOR1/*.PAK and AUDIO/S1_*.ADP
#   SS_CART    default none
#
# Builds the disc, runs it muted (sor2_slice_run.sh) and takes the screen it stops on.
# Writes OUT_DIR/{build.log,run/,screen.png,check.txt}; the last line of check.txt is
# "fault check: PASS" or "fault check: FAIL". Exit 0 only on PASS.
set -eu
[ "$#" -eq 2 ] || { echo "Usage: AUDIO_DIR=DIR $0 CASE OUT_DIR" >&2; exit 2; }
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
case=$1
rm -rf "$2"
mkdir -p "$2"
out=$(CDPATH='' cd -- "$2" && pwd)
cd "$repo_dir"
disc=$out/disc
mkdir -p "$disc/SOR1" "$disc/AUDIO"
cp "$AUDIO_DIR"/SOR1/*.PAK "$disc/SOR1/"
plant=
pack=$disc/SOR1/${case%-*}.PAK
case $case in
*-missing) rm "$pack" ;;
*-damaged) # one bit, 2,048 bytes before the end
    ./invenv.sh python -c "import sys; from pathlib import Path
p = Path(sys.argv[1]); b = bytearray(p.read_bytes()); b[-2048] ^= 1; p.write_bytes(b)" "$pack" ;;
*-large) head -c 600000 /dev/zero >> "$pack" ;;
read | lookup | song)
    cp "$AUDIO_DIR"/AUDIO/S1_8[13].ADP "$disc/AUDIO/"
    case $case in read) plant=-DSOR1_PLANT=1 ;; lookup) plant=-DSOR1_PLANT=2 ;; song) rm "$disc/AUDIO/S1_83.ADP" ;; esac ;;
*) echo "no such case: $case" >&2; exit 2 ;;
esac
build=$(AUDIO_DIR="$disc" SOR1_SLICE=1 SOR2_SLICE=0 PAD_SCRIPT=saturn/disc/gates/m33_launch.pad \
    SOR1_STOP_TICK=1200 SOR1_END_MARK=1 EXTRA_CFLAGS_ALL="$plant" \
    sh saturn/disc/build_collection.sh fault 2> "$out/build.log" | tail -n 1)
run=$out/run
sh tools/saturn/sor2_slice_run.sh "$build" "$run" 90 > /dev/null
rm -f "$run/mednafen.lck"
MEDNAFEN_HOME="$run" /opt/homebrew/bin/mednafen -ss.dbg_cem full -ss.cart "${SS_CART:-none}" -autosave 1 \
    -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na \
    -video.glvsync 0 -video.blit_timesync 0 -qtrecord "$run/capture.mov" "$build"/satiator/*.cue >> "$run/mednafen.log" 2>&1 &
pid=$!
sleep 1
kill -INT "$pid"
wait "$pid" || true
ffmpeg -nostdin -loglevel error -y -sseof -0.2 -i "$run/capture.mov" -frames:v 1 \
    -vf "scale=330:240:flags=neighbor,crop=320:240:5:0" "$out/screen.png"
rm -rf "$run/capture.mov" "$disc" "${build:?}"
if ./invenv.sh python - "$case" "$run" > "$out/check.txt" <<'EOP'
import sys
from pathlib import Path

from tools.saturn.sor2_slice_probe import find_probe, read_state

case = sys.argv[1]
f = find_probe(read_state(next(Path(sys.argv[2]).glob("mcs/*.mca")))).fields
got = {k: f[k] for k in ("stop_why", "stop_addr", "stopped_at", "res_loads", "res_requests", "res_misses",
                         "audio_starves", "audio_cd_errors")}
print(case, got)
if "-" in case:
    pack, fault = case.split("-")
    k = ("CORE", "PLAYERS", "ART", "SFX").index(pack)
    why = {"missing": 1, "large": 2, "damaged": 4}[fault]  # sor1_pack_fault_t
    ok = (f["stop_why"], f["stop_addr"], f["res_loads"]) == (5, k << 8 | why, k)
elif case == "read":
    ok = f["stopped_at"] == 1200 and f["res_requests"] == 1 and f["res_misses"] == 0
elif case == "lookup":
    ok = f["stop_why"] == 2 and f["stop_addr"] == 0x090000 and f["res_misses"] == 1
else:
    ok = f["stopped_at"] == 1200 and f["audio_cd_errors"] == 1 and f["res_requests"] == 0
sys.exit(not ok)
EOP
then echo "fault check: PASS"; else echo "fault check: FAIL"; fi >> "$out/check.txt"
cat "$out/check.txt"
tail -n 1 "$out/check.txt" | grep -q PASS
