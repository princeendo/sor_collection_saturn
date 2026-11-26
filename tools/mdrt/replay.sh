#!/bin/sh
# Function replay harness (EXP-0036). Needs the cartridge. Generate the
# translated code, build the capture runner and the replay tool, capture
# entries to the routine at ADDR (hex) on the 2,580-frame USA route (the
# route_parity.sh --combat route), and replay them against both candidates.
# Exit 0 when candidate aot shows no difference and candidate fault does.
#
# Usage: tools/mdrt/replay.sh ADDR OUT_DIR
# Environment: REPLAY_EVERY (default 1) and REPLAY_MAX (default 256) set the
# capture spacing and count; each capture is about 64 KiB.
set -eu

if [ "$#" -ne 2 ]; then
    printf 'Usage: %s ADDR OUT_DIR\n' "$0" >&2
    exit 2
fi
addr=$1
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$2"
out_dir=$(CDPATH='' cd -- "$2" && pwd)
rom="$repo_dir/local/inputs/streets-of-rage-world.gen"
route="360:- 12:S 90:- 12:S 90:- 12:S 90:- 12:S 420:- 60:R 60:- 12:S 420:- 60:R 60:- 90:R 60:-"
route="$route 180:R 120:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB 30:R 30:RB"
srcs="src/mdrt/m68k.c src/mdrt/md_bus.c src/mdrt/md_vdp.c src/mdrt/md_render.c src/mdrt/md_dac.c"
cflags="-std=c11 -Wall -Wextra -Werror -O2 -Isrc/mdrt -Itools/mdrt"

cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.m68k.aot_recomp "$rom" "$out_dir/aot_gen.c" \
    --max-insns "${AOT_MAX_INSNS:-6000}" --profile saturn/port/sor1_aot_profile.txt >/dev/null
# shellcheck disable=SC2086
clang $cflags -DMDRT_TRACE_HOOK tools/mdrt/replay_capture.c $srcs -o "$out_dir/capture"
# shellcheck disable=SC2086
clang $cflags tools/mdrt/replay_run.c $srcs "$out_dir/aot_gen.c" -o "$out_dir/replay_run"

rm -rf "$out_dir/capture-run"
# shellcheck disable=SC2086
"$out_dir/capture" --capture "$addr:${REPLAY_EVERY:-1}:${REPLAY_MAX:-256}" \
    "$out_dir/captures.bin" ntsc-u "$rom" "$out_dir/capture-run" $route > "$out_dir/capture.out"
cat "$out_dir/capture.out"

status=0
for kind in aot fault; do
    rc=0
    "$out_dir/replay_run" "$rom" "$out_dir/captures.bin" "$kind" > "$out_dir/$kind.txt" || rc=$?
    cat "$out_dir/$kind.txt"
    echo "$kind exit $rc"
    if [ "$kind" = aot ] && [ "$rc" -ne 0 ]; then status=1; fi
    if [ "$kind" = fault ] && [ "$rc" -ne 1 ]; then status=1; fi
done
exit "$status"
