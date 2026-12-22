#!/bin/sh
# M3.1b census of Streets of Rage 1 (World): build the host reference, replay
# the fourteen routes without the crash, play every effect alone, write census.json.
#
# Usage: tools/pack/sor1_census.sh OUT_DIR
#   ROM  default local/inputs/streets-of-rage-world.gen
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
cd "$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)"
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-local/inputs/streets-of-rage-world.gen}
want=dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0
have=$(shasum -a 256 "$rom" | cut -d ' ' -f 1)
if [ "$have" != "$want" ]; then
    printf '%s: SHA-256 %s, expected %s (SoR1 World)\n' "$rom" "$have" "$want" >&2
    exit 1
fi

ref=tools/host_ref/mdrt
clang -std=c11 -Wall -Wextra -Werror -O2 -I$ref -DMDRT_TRACE_HOOK \
    $ref/run_mdrt.c $ref/m68k.c $ref/md_bus.c $ref/md_vdp.c $ref/md_render.c $ref/md_dac.c \
    -o "$out/run_mdrt_census"

replay() { # NAME OPTION...
    name=$1
    shift
    rm -rf "$out/$name-run"
    "$out/run_mdrt_census" --no-ppm --lag-free --timing exact "$@" ntsc-u "$rom" "$out/$name-run" > "$out/$name.out"
    rm -rf "$out/$name-run"
}

pids=
prefixes=
for name in 1p-axel 1p-blaze 1p-adam 1p-adam-accept 2p-good-ending 2p-bad-ending \
    2p-blaze 2p-blaze-partner \
    options attract continue game-over 2p-continue 2p-game-over; do
    hold=
    case $name in *-ending | 1p-* | 2p-blaze*) hold=--hold-life ;; esac
    # shellcheck disable=SC2086
    replay "$name" $hold --rom-map "$out/$name" 0 --script "research/m3.1b-routes/$name.txt" &
    pids="$pids $!"
    prefixes="$prefixes $out/$name"
done

# Effect n ($A0 + n) alone on the options screen from frame 1800 + 1200 n; $E1
# (stop all) before the first and 600 frames after each.
printf '600:- 12:S 300:- 12:S 58600:-\n' > "$out/effects.txt"
{
    printf 'E1\n'
    n=160
    while [ "$n" -lt 208 ]; do
        printf '%x\nE1\n' "$n"
        n=$((n + 1))
    done
} > "$out/effects.list"
replay effects --script "$out/effects.txt" --frame-extra "$out/effects.log" F1F0,F220 \
    --snd-inject 1200 600 97 --snd-list "$out/effects.list" --zram-final "$out/zram.bin" &
pids="$pids $!"
for pid in $pids; do wait "$pid"; done

# shellcheck disable=SC2086
./invenv.sh python -m tools.pack.sor1_census "$rom" "$out/zram.bin" "$out/effects.log" "$out/census.json" $prefixes
