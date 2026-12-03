#!/bin/sh
# M2.1a size census of Streets of Rage 2 (USA): build the census host
# reference, run it over the three whole-game routes (EXP-0067) and four
# Stage 1 routes that select each character, then write the report.
#
# Usage: tools/pack/sor2_census.sh OUT_DIR
#   ROM     default local/inputs/streets-of-rage-2-usa.md
#   ROUTES  default local/mdrt/exp67 (all-{brawl,air,grapple}/route.txt)
#
# Needs the cartridge and the untracked routes; writes only under OUT_DIR.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
routes=${ROUTES:-"$repo_dir/local/mdrt/exp67"}
cd "$repo_dir"

# The routes and the player-table names are for this cartridge only.
want=4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1
have=$(shasum -a 256 "$rom" | cut -d ' ' -f 1)
if [ "$have" != "$want" ]; then
    printf '%s: SHA-256 %s, expected %s (SoR2 USA)\n' "$rom" "$have" "$want" >&2
    exit 1
fi

# The routes were recorded with the lifted natives in transfer timing
# (EXP-0067); a census build must replay them the same way to stay in step.
clang -std=c11 -Wall -Wextra -Werror -O2 -Itools/host_ref/mdrt -DMDRT_TRACE_HOOK \
    -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
    tools/host_ref/mdrt/run_mdrt.c tools/host_ref/mdrt/m68k.c tools/host_ref/mdrt/md_bus.c \
    tools/host_ref/mdrt/md_vdp.c tools/host_ref/mdrt/md_render.c tools/host_ref/mdrt/md_dac.c \
    tools/host_ref/sor2_lifted_seed/sor2/*.c -o "$out/run_mdrt_census"

census() { # NAME TIMING ROUTE...
    name=$1
    timing=$2
    shift 2
    rm -rf "$out/$name-run"
    "$out/run_mdrt_census" --no-ppm --hold-life --natives sor2 --timing "$timing" \
        --rom-map "$out/$name" 1400 ntsc-u "$rom" "$out/$name-run" "$@" > "$out/$name.out"
    rm -rf "$out/$name-run"
}

for style in brawl air grapple; do
    # shellcheck disable=SC2046
    census "all-$style" transfer $(cat "$routes/all-$style/route.txt") &
done

# Stage 1 with each character: 0-3 Right presses on the select screen
# (frames 1336-1524), then EXP-0042's fight block twelve times.
block="200:R 20:RB 20:R 20:RB 20:R 20:RB 20:R 20:B 20:B 20:RB 20:R 20:RB 20:B"
block="$block 20:RB 20:R 20:B 20:RB 20:B 20:RB 20:B 40:R"
fight=""
i=0
while [ "$i" -lt 12 ]; do
    fight="$fight $block"
    i=$((i + 1))
done
for n in 0 1 2 3; do
    sel="100:-"
    k=0
    while [ "$k" -lt "$n" ]; do
        sel="$sel 6:R 20:-"
        k=$((k + 1))
    done
    sel="$sel $((100 - 26 * n)):-"
    # shellcheck disable=SC2086
    census "char$n" exact 300:- 300:- 300:- 12:S 200:- 12:S 200:- 12:S $sel 12:S 300:- 12:S $fight &
done
wait

shasum -a 256 "$rom" "$routes"/all-*/route.txt | sed "s#  $repo_dir/#  #" > "$out/inputs.sha256"
"$repo_dir/invenv.sh" python -m tools.pack.sor2_census "$rom" "$out" \
    "$out/all-brawl" "$out/all-air" "$out/all-grapple" \
    "$out/char0" "$out/char1" "$out/char2" "$out/char3" \
    --command "tools/pack/sor2_census.sh $1"
