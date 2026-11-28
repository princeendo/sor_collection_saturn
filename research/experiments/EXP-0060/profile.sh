#!/bin/sh
# Widen the native-aware SoR2 profile for the hand-off (EXP-0060): trace
# frames 9,601-28,740 of this experiment's route with the natives (the rest
# of a group loop now runs as 68000 code after a hand-off), add the entry
# weights to BASE_PROFILE, keep its zero-weight fallbacks, sort by weight.
set -eu
if [ "$#" -ne 2 ]; then
    printf 'Usage: %s BASE_PROFILE OUT_PROFILE\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
base=$(CDPATH='' cd -- "$(dirname -- "$1")" && pwd)/$(basename -- "$1")
out=$(CDPATH='' cd -- "$(dirname -- "$2")" && pwd)/$(basename -- "$2")
cd "$repo_dir"
work=$(mktemp -d "${TMPDIR:-/tmp}/exp60-profile.XXXXXX")
rom=local/inputs/streets-of-rage-2-usa.md
sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
    -DMDRT_TRACE_HOOK $sources src/native/sor2/*.c -o "$work/trace-runner"
mkfifo "$work/trace"
./invenv.sh python -m tools.m68k.profile_entries "$rom" "$work/trace" \
    --skip 001A4E --skip 001A52 --skip 001A6C --skip 001A70 --output "$work/tail.profile" &
reader=$!
# shellcheck disable=SC2046
MDRT_TRACE_FILE="$work/trace" MDRT_TRACE_FIRST=9601 MDRT_TRACE_LAST=28740 \
    "$work/trace-runner" --natives sor2 --timing transfer --no-ppm \
    ntsc-u "$rom" "$work/run" $(cat "$here/route.txt") > "$work/trace.out"
wait "$reader"
./invenv.sh python - "$base" "$work/tail.profile" "$out" <<'PY'
import sys
from collections import Counter
from pathlib import Path

base, tail, out = map(Path, sys.argv[1:])


def counts(path):
    result = Counter()
    for line in path.read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            pc, count, *_ = line.split()
            result[int(pc, 16)] += int(count)
    return result


baseline = counts(base)
added = counts(tail)
print(f"{len(added.keys() - baseline.keys())} new profile entries")
merged = baseline.copy()
merged.update(added)
with out.open("w") as output:
    output.write("# Native-aware profile with EXP-0060's route (frames 9,601-28,740, hand-off).\n")
    for pc, count in sorted(merged.items(), key=lambda item: (-item[1], item[0])):
        output.write(f"{pc:06X} {count}\n")
PY
rm -r "$work"
