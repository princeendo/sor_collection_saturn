#!/bin/sh
# Prepare the route include and matching host checks for the SoR2 route
# into the Barbon fight (EXP-0060): EXP-0059's 22,320 frames, then 107
# searched 60-frame chunks (route_search.py --goal lounge) through stage
# sections 10 and 12; the last, a punch combo, lands the hit that calls the
# one-frame hit-stop at $00E816.
set -eu
if [ "$#" -ne 1 ]; then
    printf 'Usage: %s NEW_WORK_DIR\n' "$0" >&2
    exit 2
fi
here=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$here/../../.." && pwd)
mkdir -- "$1"
work=$(CDPATH='' cd -- "$1" && pwd)
cd "$repo_dir"
rom=local/inputs/streets-of-rage-2-usa.md
route=$(cat "$here/route.txt")
profile=saturn/port/sor2_aot_profile_natives.txt

./invenv.sh python - "$here/route.txt" "$work" <<'PY'
import sys
from pathlib import Path

from tools.mdrt.route_load import spans_to_c

spans = Path(sys.argv[1]).read_text().split()
if sum(int(span.partition(":")[0]) for span in spans) != 28740:
    raise ValueError("Expected exactly 28,740 frames")
entries = "\n".join(f"    {spans_to_c(span)}" for span in spans)
# Boot to the alley fight, the walk to Jack, Jack's first 600 frames, the
# rest of Jack and the lounge, section 10, section 12 to the last chunk,
# and the last chunk (the hit-stop).
(Path(sys.argv[2]) / "route.inc").write_text(
    "static const bench_span_t k_route[] = {\n" + entries + "\n};\n"
    "static const uint16_t k_window_end[] = "
    "{ 2400, 9600, 13560, 14160, 22268, 26656, 28680, 28740 };\n"
)
PY

sources="tools/mdrt/run_mdrt.c src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
./invenv.sh python -m tools.m68k.native_list src/native/sor2/sor2_natives.c > "$work/natives.txt"
./invenv.sh python -m tools.m68k.aot_recomp "$rom" "$work/aot.c" \
    --max-insns 6000 --profile "$profile" --timing transfer --natives "$work/natives.txt"
./invenv.sh python -m tools.m68k.test_points "$rom" --profile "$profile" > "$work/points.c"
# shellcheck disable=SC2086
clang -std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -DMDRT_ENABLE_AOT -DMDRT_TEST_POINTS \
    -DMDRT_NATIVE_SOR2 -DNAT_CHECK_ALIGN -DMDRT_PROFILE $sources src/native/sor2/*.c \
    "$work/aot.c" "$work/points.c" -o "$work/host"
# shellcheck disable=SC2086
"$work/host" --natives sor2 --timing transfer --no-ppm --frame-stats "$work/host.stats" \
    --wram-trace "$work/host.wram" ntsc-u "$rom" "$work/run" $route > "$work/host.out"
./invenv.sh python -m tools.saturn.bench_check "$work/host.wram" > "$work/check.inc"
shasum -a 256 < "$work/host.wram" > "$work/host.wram.sha"
rm "$work/host.wram" "$work/aot.c" "$work/points.c" "$work/host"
rmdir "$work/run"
head -1 "$work/host.out"
