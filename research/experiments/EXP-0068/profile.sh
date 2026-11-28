#!/bin/sh
# Whole-game native-aware SoR2 profile (EXP-0068): trace each whole-game bot
# route (EXP-0067, life held) from start to end with the natives, count the
# block entries of each, sum them, and add the base profile's entries that
# no route reached (its zero-weight fallbacks among them). Sorted by weight.
#
# The trace runner links the transfer test point table made from
# BASE_PROFILE (EXP-0069): without it the runs leave the routes (transfer
# timing takes interrupts at test points), and EXP-0068's first profile was
# traced that way.
#
# Usage: profile.sh BASE_PROFILE OUT_PROFILE ROUTE_FILE...
set -eu
if [ "$#" -lt 3 ]; then
    printf 'Usage: %s BASE_PROFILE OUT_PROFILE ROUTE_FILE...\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
abspath() { printf '%s/%s\n' "$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)" "$(basename -- "$1")"; }
base=$(abspath "$1")
out=$(abspath "$2")
shift 2
routes=
for r in "$@"; do routes="$routes $(abspath "$r")"; done
cd "$repo_dir"
work=$(mktemp -d "$repo_dir/local/exp68-profile.XXXXXX")
rom=local/inputs/streets-of-rage-2-usa.md
sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
./invenv.sh python -m tools.m68k.test_points "$rom" --profile "$base" > "$work/points.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
    -DMDRT_TRACE_HOOK -DMDRT_TEST_POINTS $sources src/native/sor2/*.c "$work/points.c" \
    -o "$work/trace-runner"
n=0
for route in $routes; do
    n=$((n + 1))
    (
        mkfifo "$work/trace$n"
        ./invenv.sh python -m tools.m68k.profile_entries "$rom" "$work/trace$n" \
            --skip 001A4E --skip 001A52 --skip 001A6C --skip 001A70 \
            --output "$work/route$n.profile" &
        reader=$!
        # shellcheck disable=SC2046
        MDRT_TRACE_FILE="$work/trace$n" MDRT_TRACE_FIRST=1 MDRT_TRACE_LAST=999999 "$work/trace-runner" --natives sor2 --timing transfer \
            --hold-life --no-ppm ntsc-u "$rom" "$work/run$n" $(cat "$route") > "$work/trace$n.out"
        wait "$reader"
        printf 'route %s: %s\n' "$n" "$(head -1 "$work/trace$n.out")"
    ) &
done
wait
# A failed route leaves no summary line; stop rather than write a partial profile.
i=0
while [ "$i" -lt "$n" ]; do
    i=$((i + 1))
    if ! grep -q 'faulted=0' "$work/trace$i.out" 2>/dev/null; then
        printf 'route %s did not finish cleanly; work folder kept: %s\n' "$i" "$work" >&2
        exit 1
    fi
done
./invenv.sh python - "$base" "$out" "$work"/route*.profile <<'PY'
import sys
from collections import Counter
from pathlib import Path

base, out, *routes = map(Path, sys.argv[1:])


def counts(path):
    result = Counter()
    for line in path.read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            pc, count, *_ = line.split()
            result[int(pc, 16)] += int(count)
    return result


baseline = counts(base)
whole = Counter()
for route in routes:
    whole.update(counts(route))
merged = whole.copy()
for pc, count in baseline.items():
    merged.setdefault(pc, 0)
print(f"{len(whole)} entries reached, {len(whole.keys() - baseline.keys())} new;"
      f" {len(baseline.keys() - whole.keys())} base entries kept at weight 0")
with out.open("w") as output:
    output.write("# Native-aware translator profile for Streets of Rage 2 (USA, NATIVES=1).\n"
                 "# Whole-game weights (EXP-0068): block entries of EXP-0067's three\n"
                 "# whole-game bot routes (brawl, air, grapple; life held), summed; wait\n"
                 "# loops skipped (001A4E/001A52, 001A6C/001A70). Entries of the previous\n"
                 "# profile that no route reached follow at weight 0.\n")
    for pc, count in sorted(merged.items(), key=lambda item: (-item[1], item[0])):
        output.write(f"{pc:06X} {count}\n")
PY
rm -r "$work"
