#!/bin/sh
# EXP-0070: per-frame 68000 and VDP work of the second and third games on the
# host runtime (run_mdrt, -DMDRT_PROFILE), transfer timing, interpreter only.
# Runs: each game's attract mode (no input), the same scripted play
# (play-sor2.txt, play-sor3.txt; life held) and the second game's whole-game
# `brawl` route (EXP-0068), without and with its natives. Writes
# OUT/<run>.csv (--frame-stats), OUT/<run>.extra (--frame-extra: VDP
# registers, sound writes, label bytes) and OUT/<run>.out (summary).
#
# Usage: measure.sh OUT          (INPUTS: folder of the cartridges, default local/inputs)
set -eu
if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
inputs=$(CDPATH='' cd -- "${INPUTS:-$repo_dir/local/inputs}" && pwd)
cd "$repo_dir"
rom2=$inputs/streets-of-rage-2-usa.md
rom3=$inputs/streets-of-rage-3-usa.md
sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_PROFILE $sources -o "$out/run_prof"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_PROFILE -DMDRT_NATIVE_SOR2 $sources \
    src/native/sor2/*.c -o "$out/run_prof_nat"
# Label bytes. Second game: player 1 object in use ($FFEF00 word), stage
# ($FFFC43). Third game: player 1 maximum life ($FFDF6D, nonzero while the
# player object exists), then three bytes that differ between its demos.
lab2=EF00,EF01,FC43
lab3=DF6D,E00D,FF19,FA6C
run() { # NAME BINARY LABELS ARGS...
    name=$1 bin=$2 labels=$3
    shift 3
    "$out/$bin" --no-ppm --timing transfer --frame-stats "$out/$name.csv" \
        --frame-extra "$out/$name.extra" "$labels" "$@" > "$out/$name.out" 2>&1 || true
    printf '%s: %s\n' "$name" "$(head -1 "$out/$name.out")"
}
idle=60000:-
route=research/experiments/EXP-0068/route-all-brawl.txt
# shellcheck disable=SC2046
run attract2 run_prof "$lab2" ntsc-u "$rom2" "$out/attract2.run" "$idle" &
run attract3 run_prof "$lab3" ntsc-u "$rom3" "$out/attract3.run" "$idle" &
# shellcheck disable=SC2046
run play2 run_prof "$lab2" --hold-life ntsc-u "$rom2" "$out/play2.run" $(cat "$here/play-sor2.txt") &
# shellcheck disable=SC2046
run play3 run_prof "$lab3" --hold-byte DF6C 52 ntsc-u "$rom3" "$out/play3.run" $(cat "$here/play-sor3.txt") &
# shellcheck disable=SC2046
run route2 run_prof "$lab2" --hold-life ntsc-u "$rom2" "$out/route2.run" $(cat "$route") &
# shellcheck disable=SC2046
run route2nat run_prof_nat "$lab2" --natives sor2 --hold-life ntsc-u "$rom2" "$out/route2nat.run" $(cat "$route") &
wait
status=0
for f in "$out"/*.out; do
    grep -q 'faulted=0' "$f" || { printf 'run faulted or failed: %s\n' "$f" >&2; status=1; }
done
rm -rf "$out"/*.run
exit "$status"
