#!/bin/sh
# Prepare profiles and matching host checks for the SoR2 route to Jack
# (EXP-0057). route.txt is EXP-0056's 9,600 frames followed by 76 searched
# 60-frame chunks (route_search.py); Jack is on screen from frame 13,556.
set -eu
if [ "$#" -ne 2 ]; then
    printf 'Usage: %s NEW_WORK_DIR BASE_PROFILE\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
profile=$(CDPATH='' cd -- "$(dirname -- "$2")" && pwd)/$(basename -- "$2")
mkdir -- "$1"
work=$(CDPATH='' cd -- "$1" && pwd)
cd "$repo_dir"
rom=local/inputs/streets-of-rage-2-usa.md
route=$(cat "$here/route.txt")

./invenv.sh python - "$here/route.txt" "$work" <<'PY'
import sys
from pathlib import Path

from tools.mdrt.route_load import spans_to_c

spans = Path(sys.argv[1]).read_text().split()
if sum(int(span.partition(":")[0]) for span in spans) != 14160:
    raise ValueError("Expected exactly 14,160 frames")
entries = "\n".join(f"    {spans_to_c(span)}" for span in spans)
# EXP-0056's six windows, the walk and fights to Jack, and Jack's first 600 frames.
(Path(sys.argv[2]) / "route.inc").write_text(
    "static const bench_span_t k_route[] = {\n" + entries + "\n};\n"
    "static const uint16_t k_window_end[] = "
    "{ 2400, 3000, 6600, 8400, 9000, 9600, 13560, 14160 };\n"
)
PY

# The source list and route consist only of fixed, space-separated words.
sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN \
    -DMDRT_TRACE_HOOK $sources src/native/sor2/*.c -o "$work/trace-runner"
# shellcheck disable=SC2086
MDRT_TRACE_FILE="$work/tail.trace" MDRT_TRACE_FIRST=9601 MDRT_TRACE_LAST=14160 \
    "$work/trace-runner" --natives sor2 --timing transfer --no-ppm \
    ntsc-u "$rom" "$work/trace-run" $route > "$work/trace.out"
./invenv.sh python -m tools.m68k.profile_entries "$rom" "$work/tail.trace" \
    --skip 001A4E --skip 001A52 --output "$work/tail.profile"
rm "$work/tail.trace"

./invenv.sh python - "$profile" "$work" <<'PY'
import sys
from collections import Counter
from pathlib import Path

profile, work = map(Path, sys.argv[1:])


def counts(path):
    result = Counter()
    for line in path.read_text().splitlines():
        if line.strip() and not line.startswith("#"):
            pc, count, *_ = line.split()
            result[int(pc, 16)] += int(count)
    return result


baseline = counts(profile)
tail = counts(work / "tail.profile")
print(f"{len(tail.keys() - baseline.keys())} new profile entries")
merged = baseline.copy()
merged.update(tail)  # Keep the baseline's unweighted fallback entries.
with (work / "candidate.profile").open("w") as output:
    output.write("# Native-aware profile with EXP-0057's route to Jack (frames 9,601-14,160).\n")
    for pc, count in sorted(merged.items(), key=lambda item: (-item[1], item[0])):
        output.write(f"{pc:06X} {count}\n")
PY

./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > "$work/natives.txt"
for label in base candidate; do
    case "$label" in
        base) selected=$profile ;;
        candidate) selected=$work/candidate.profile ;;
    esac
    ./invenv.sh python -m tools.m68k.aot_recomp "$rom" "$work/$label-aot.c" \
        --max-insns 6000 --profile "$selected" --timing transfer --natives "$work/natives.txt"
    ./invenv.sh python -m tools.m68k.test_points "$rom" --profile "$selected" > "$work/$label-points.c"
    # shellcheck disable=SC2086
    clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS \
        -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -DMDRT_PROFILE $sources src/native/sor2/*.c \
        "$work/$label-aot.c" "$work/$label-points.c" -o "$work/$label-host"
    # shellcheck disable=SC2086
    "$work/$label-host" --natives sor2 --timing transfer --no-ppm --frame-stats "$work/$label.stats" \
        --wram-trace "$work/$label.wram" ntsc-u "$rom" "$work/$label-run" $route > "$work/$label.out"
    ./invenv.sh python -m tools.saturn.bench_check "$work/$label.wram" > "$work/$label-check.inc"
    shasum -a 256 < "$work/$label.wram" > "$work/$label.wram.sha"
    rm "$work/$label.wram" "$work/$label-aot.c" "$work/$label-points.c" "$work/$label-host"
    head -1 "$work/$label.out"
done
rm "$work/trace-runner"
cmp "$work/base.wram.sha" "$work/candidate.wram.sha"
cmp "$work/base-check.inc" "$work/candidate-check.inc"
