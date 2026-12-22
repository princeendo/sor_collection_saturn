#!/bin/sh
# The host whole-game run of SoR1's lifted code against the lag-free reference,
# tick by tick (tests/parity/sor1_native_run.c says what is compared). Needs the
# cartridge.
#
# Usage: tests/parity/sor1_native_run.sh OUT_DIR
#   MODE    native (default), or reference: only check that the reference is at a
#           frame wait on every tick, which the comparison rests on
#   ROUTES  only these routes; default all of tools/decomp/sor1_routes.sh
#   ROM     default local/inputs/streets-of-rage-world.gen
#   CORE    a CORE.PAK built before, beside its PLAYERS.PAK and ART.PAK
#   JOBS    routes at once (default 4)
# Writes OUT_DIR/native_run.txt; its last line is "native run: PASS" or
# "native run: FAIL" ("reference: ..." in that mode). Exit 0 only on PASS.
#
# Until M3.2b has lifted the reset and the main loop, native mode fails at tick 0
# with "native code not lifted: $000208".
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
cd "$repo_dir"
# shellcheck source=tools/decomp/sor1_routes.sh
. tools/decomp/sor1_routes.sh
m=tools/host_ref/mdrt
mode=${MODE:-native}
case $mode in
    native) label="native run" only= ;;
    reference) label=reference only=--reference-only ;;
    *) echo "MODE is native or reference" >&2; exit 2 ;;
esac
report="$out/native_run.txt"
: > "$report" # before the build: an old report must not outlive a failed one
core=${CORE:-}
if [ -z "$core" ]; then
    ./invenv.sh python -m tools.pack.pack_sor1 "$out/packs" --rom "$rom" > "$out/pack.out"
    core="$out/packs/SOR1/CORE.PAK"
fi
# UBSan costs little beside the interpreter; the parity harness has ASan.
clang -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=undefined \
    -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -DSOR_GAME_ID=1 -DSOR1_CHECK_ALIGN \
    -I$m -Isrc/common -Isrc/sor1/game -Isrc/sor2/render \
    tests/parity/sor1_native_run.c $m/m68k.c $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c \
    src/sor1/game/*.c src/sor2/render/sor2_vdp_port.c src/common/sat_spak.c src/common/sat_crc32.c \
    src/common/sor_game_mem.c src/common/sor_fiber.c src/common/sor_fiber_host.c -o "$out/sor1_native_run"

cat > "$out/route.sh" <<'EOF'
#!/bin/sh
. tools/decomp/sor1_routes.sh
rm -rf "${OUT:?}/run-$1"
ulimit -t 3600 # native code that never yields
# shellcheck disable=SC2046
"$OUT/sor1_native_run" "$ROM" "$CORE" "research/m3.1b-routes/$1.txt" "$(sor1_console "$1")" "$OUT/run-$1" \
    $(sor1_hold "$1") $ONLY > "$OUT/$1.out" 2>&1 && : > "$OUT/$1.ok"
rm -rf "${OUT:?}/run-$1"
EOF
routes=${ROUTES:-$(sor1_routes)}
for r in $routes; do rm -f "$out/$r.ok"; done
export OUT="$out" ROM="$rom" CORE="$core" ONLY="$only"
# shellcheck disable=SC2086
printf '%s\n' $routes | xargs -P "${JOBS:-4}" -I R sh "$out/route.sh" R || true

ok=1
for r in $routes; do
    [ -f "$out/$r.ok" ] || ok=0
    { echo "$r: $(tail -n 1 "$out/$r.out")"; grep '^tick' "$out/$r.out" | sed 's/^/  /' || true; } >> "$report"
done
if [ "$ok" = 1 ]; then echo "$label: PASS" >> "$report"; else echo "$label: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
