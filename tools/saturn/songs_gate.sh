#!/bin/sh
# Stream every looping song of a game in Mednafen through the audio gate
# (exec_gate --flow audio), on both cartridge settings.
#
# saturn/disc/gates/m31c_audio.pad is this flow for S1_90; here its waits are
# worked out from each song's lengths: three wraps, the mode toggle, one more wrap.
# S2_17 wraps once in 19 minutes: m21b_s17_wrap.pad, one wrap, audio_gate alone.
#
# Usage: GAME=1|2 tools/saturn/songs_gate.sh AUDIO_DIR OUT_DIR
#   AUDIO_DIR  has AUDIO/, every .ADP and .json (render_bgm_streams --game sorN render)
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
case ${GAME-} in 1 | 2) ;; *) echo "GAME=1 or GAME=2" >&2; exit 2 ;; esac
export GAME
songs=${SONGS:-$(./invenv.sh python -c '
import json, os
tracks = json.load(open("tools/pack/bgm_tables.json"))["sor" + os.environ["GAME"]]["tracks"]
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
[ "$song" = S2_17 ] && long=1 || long=
seconds=$(./invenv.sh python - "$AUDIO/AUDIO/$song.json" "$dir/song.pad" << 'PY'
import json, os, sys
d = json.load(open(sys.argv[1]))
rate = d["rate_hz"]
intro, loop = d["loop_start"] / rate, d["loop_seconds"]
before, after = round((intro + 3 * loop + 8) * 60), round((intro + loop + 8) * 60)
launch = "2:R\n10:-\n2:A" if os.environ["GAME"] == "2" else "2:A"
gap = min(1500, before // 4)  # effects at the start, spread over a short song
rest = before - 3 * gap - 128
open(sys.argv[2], "w").write(
    f"60:-\n{launch}\n{gap}:-\n2:A\n60:-\n2:B\n{2 * gap}:-\n2:A\n60:-\n2:B\n{rest}:-\n"
    f"2:Y\n180:-\n2:Y\n{after}:-\n30:SM\n120:-\n"
)
print(round((before + after) / 60 * 1.25 + 60))
PY
)
pad="$dir/song.pad"
[ -z "$long" ] || { seconds=1175 pad=saturn/disc/gates/m21b_s17_wrap.pad; }
export "SOR${GAME}_PACKS=1"
SOR2_SLICE=0 PACK_GAME="$GAME" AUDIO_DIR="$AUDIO" AUDIO_TRACK="$song.ADP" PAD_SCRIPT="$pad" \
    saturn/disc/build_collection.sh "songs-$song" > "$dir/build.txt" 2> "$dir/build.err" || true
build=$(sed -n 's/^Build directory: //p' "$dir/build.err")
trap 'rm -rf "${build:?}"' EXIT
[ -s "$dir/build.txt" ] || exit 1
for cart in none extram4; do
    {
        set -- run "$build" "$dir" "$cart" --seconds "$seconds" --cart "$cart" --game "$GAME" --no-record --wav
        if [ -n "$long" ]; then
            ./invenv.sh python -m tools.saturn.exec_gate "$@" --flow none || true
            ./invenv.sh python -m tools.saturn.audio_gate "$dir/$cart".*/capture.wav "$AUDIO/AUDIO/$song.ADP" \
                --wraps 1 --out "$dir/$cart.json" &&
                ! grep -qE '"scan_complete": false|"side": "both"' "$dir/$cart.json" &&
                [ "$(grep -cE '"audio_(starves|late|cd_errors)": 0,?$' "$dir/$cart".*/diag.json)" = 3 ] &&
                echo "GATE PASS (audio_gate alone, 1 wrap)"
        else
            ./invenv.sh python -m tools.saturn.exec_gate "$@" --flow audio --track "$song.ADP"
        fi
    } > "$dir/$cart.txt" 2>&1 &
done
wait
find "$dir" -name '*.wav' -delete
EOF
for s in $songs; do rm -rf "${out:?}/$s"; done
export AUDIO="$audio" OUT="$out"
# shellcheck disable=SC2086
printf '%s\n' $songs | xargs -P "${JOBS:-3}" -n 1 sh "$out/song.sh" || true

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
