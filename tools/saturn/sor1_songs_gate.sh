#!/bin/sh
# M3.1c: stream every looping SoR1 song in Mednafen through the audio gate
# (exec_gate --flow audio), on both cartridge settings.
#
# saturn/disc/gates/m31c_audio.pad is this flow for S1_90; here its waits are
# worked out from each song's lengths: three wraps, the mode toggle, one more wrap.
#
# Usage: tools/saturn/sor1_songs_gate.sh AUDIO_DIR OUT_DIR
#   AUDIO_DIR  has AUDIO/, every S1_XX.ADP and .json (render_bgm_streams --game sor1 render)
#   SONGS      only these ("S1_81 S1_84"); default every looping song
#   JOBS       songs at once (default 3; each runs two emulators in real time)
# Writes OUT_DIR/songs.txt: a line per run; the last is "songs: PASS" or "songs:
# FAIL". Recordings and discs are deleted. Hours of machine time.
set -eu
if [ "$#" -ne 2 ]; then
    printf 'Usage: %s AUDIO_DIR OUT_DIR\n' "$0" >&2
    exit 2
fi
audio=$(CDPATH='' cd -- "$1" && pwd)
mkdir -p "$2"
out=$(CDPATH='' cd -- "$2" && pwd)
cd "$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)"
songs=${SONGS:-$(./invenv.sh python -c '
import json
tracks = json.load(open("tools/pack/bgm_tables.json"))["sor1"]["tracks"]
print(*[t["name"] for t in tracks if not t.get("oneshot")])
')}
[ -n "$songs" ] || { echo "no songs" >&2; exit 1; }
: > "$out/songs.txt"

cat > "$out/song.sh" << 'EOF'
#!/bin/sh
set -eu
song=$1
dir="$OUT/$song"
rm -rf "${OUT:?}/$song"
mkdir -p "$dir"
seconds=$(./invenv.sh python - "$AUDIO/AUDIO/$song.json" "$dir/song.pad" << 'PY'
import json, sys
d = json.load(open(sys.argv[1]))
rate = d["rate_hz"]
intro, loop = d["loop_start"] / rate, d["loop_seconds"]
before, after = round((intro + 3 * loop + 8) * 60), round((intro + loop + 8) * 60)
open(sys.argv[2], "w").write(
    f"60:-\n2:A\n1500:-\n2:A\n60:-\n2:B\n2940:-\n2:A\n600:-\n2:B\n{before - 5106}:-\n"
    f"2:Y\n180:-\n2:Y\n{after}:-\n30:SM\n120:-\n"
)
print(round((before + after) / 60 * 1.25 + 60))
PY
)
SOR2_SLICE=0 SOR1_PACKS=1 PACK_GAME=1 AUDIO_DIR="$AUDIO" AUDIO_TRACK="$song.ADP" PAD_SCRIPT="$dir/song.pad" \
    saturn/disc/build_collection.sh "songs-$song" > "$dir/build.txt" 2> "$dir/build.err" || true
build=$(sed -n 's/^Build directory: //p' "$dir/build.err")
trap 'rm -rf "${build:?}"' EXIT
[ -s "$dir/build.txt" ] || exit 1
for cart in none extram4; do
    ./invenv.sh python -m tools.saturn.exec_gate run "$build" "$dir" "$cart" --seconds "$seconds" --cart "$cart" \
        --flow audio --game 1 --track "$song.ADP" --no-record --wav > "$dir/$cart.txt" 2>&1 &
done
wait
find "$dir" -name '*.wav' -delete
EOF
for s in $songs; do rm -rf "${out:?}/$s"; done
export AUDIO="$audio" OUT="$out"
# shellcheck disable=SC2086
printf '%s\n' $songs | xargs -P "${JOBS:-3}" -I S sh "$out/song.sh" S || true

ok=1
for s in $songs; do
    for cart in none extram4; do
        f="$out/$s/$cart.txt"
        if grep -q '^GATE PASS' "$f" 2> /dev/null; then echo "$s $cart PASS"; else
            ok=0
            echo "$s $cart FAIL"
            grep -i fail "$f" 2> /dev/null | sed 's/^/  /' || true
        fi
    done
done > "$out/songs.txt"
if [ "$ok" = 1 ]; then echo "songs: PASS" >> "$out/songs.txt"; else echo "songs: FAIL" >> "$out/songs.txt"; fi
cat "$out/songs.txt"
[ "$ok" = 1 ]
