#!/bin/sh
# SoR1's native sound driver (src/sor1/sound) against the cartridge's at $072914:
# 1. every request on its own, without the game (tests/parity/sor1_sound_soak.c);
# 2. the whole native game with it, on the recorded routes: work RAM and the sound
#    hardware's writes against the reference's (tests/parity/sor1_sound_run.c);
# 3. planted faults, each of which one named check must reject;
# 4. the same game with the Saturn's sound layer (src/sor1/saturn/sor1_sat_sound.c) around the
#    driver, Streamed and Synthesized (tests/parity/sor1_sat_sound_run.c): the driver's memory and writes stay the
#    reference's, the stream is the song the driver plays, and $A01FF6's answers, from the layer's
#    own count of frames, are the reference's but for one in 200 at most. OUT_DIR/sat-ROUTE.log
#    and synth-ROUTE.log list what it asks of the SCSP, by tick;
# 5. what the soak did not run of the cartridge's driver, tables included, and the lines
#    of the native one that neither 1 nor 2 ran.
# Needs the cartridge.
#
# Usage: tests/parity/sor1_sound_run.sh OUT_DIR
#   ROUTES  only these routes; default all of tools/decomp/sor1_routes.sh. The first must have a
#           fade of the music (1p-adam-accept has): a planted fault is caught by it alone
#   ROM     default local/inputs/streets-of-rage-world.gen
#   CORE    a CORE.PAK built before, beside its PLAYERS.PAK and ART.PAK
#   JOBS    programs at once (default 3)
# Writes OUT_DIR/sound_run.txt; its first line names the source, its last is
# "sound run: PASS" or "sound run: FAIL". Exit 0 only on PASS.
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
snd=src/sor1/sound/sor1_snd.c
report="$out/sound_run.txt"
echo "$(sor1_native_source), sound $(cat src/sor1/sound/*.[ch] src/sor1/saturn/sor1_sat_sound.c tests/parity/sor1_*sound_*.* | shasum -a 256 | cut -c 1-64)" > "$report"
core=${CORE:-}
if [ -z "$core" ]; then
    ./invenv.sh python -m tools.pack.pack_sor1 "$out/packs" --rom "$rom" > "$out/pack.out"
    core="$out/packs/SOR1/CORE.PAK"
fi

cc() { # clang's arguments
    clang -std=c11 -Wall -Wextra -Werror -O2 -fsanitize=undefined -fno-sanitize-recover=undefined \
        -Wno-unknown-attributes -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -DSOR_GAME_ID=1 -DSOR1_RENDER -DSOR1_CHECK_ALIGN \
        -I$m -Isrc/common -Isrc/sor1/game -Isrc/sor1/sound -Isrc/sor2/render -Itests/parity/host_yaul "$@"
}
mkdir -p "$out/obj"
rm -f "$out/obj"/*.o "$out"/*.profraw "$out"/*.ok
for f in src/sor1/game/*.c src/sor2/render/sor2_vdp_port.c src/common/sat_spak.c src/common/sat_crc32.c \
    src/common/sor_game_mem.c src/common/sor_fiber.c src/common/sor_fiber_host.c \
    $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c tests/parity/sor1_sound_run.c; do
    cc -c "$f" -o "$out/obj/$(basename "$f" .c).o"
done
cc -Dmdrt_trace_insn=sound_trace_insn -c $m/m68k.c -o "$out/obj/m68k.o"
build_run() { # OUT DRIVER_SOURCE [options]
    b_out=$1
    shift
    cc "$@" "$out/obj"/*.o -o "$b_out"
}
build_sat() { # OUT LAYER_SOURCE
    cc -Isrc/sor1/saturn -Itests/parity "-DLAYER=\"$2\"" -c tests/parity/sor1_sat_sound_run.c -o "$out/sat.o"
    # shellcheck disable=SC2046
    cc "$out/sat.o" "$snd" $(find "$out/obj" -name '*.o' ! -name sor1_sound_run.o) -o "$1"
}
build_soak() { # OUT DRIVER_SOURCE [options]
    b_out=$1
    shift
    cc "$@" tests/parity/sor1_sound_soak.c src/sor1/game/sor1_data.c $m/m68k.c src/common/sat_spak.c \
        src/common/sat_crc32.c src/common/sor_game_mem.c -o "$b_out"
}
build_run "$out/run" "$snd" -fprofile-instr-generate -fcoverage-mapping
build_soak "$out/soak" "$snd" -fprofile-instr-generate -fcoverage-mapping
layer="$repo_dir/src/sor1/saturn/sor1_sat_sound.c"
build_sat "$out/sat" "$layer"

# A fault: the program (soak, the first route, or that with the layer, Streamed), the line that must reject it, and what
# it changes. Each soak fault is one that the checks before the named one let pass.
cat > "$out/faults" <<'EOF'
soak|^\$A[0-9] alone, .* work RAM F001|s/sor1_w8(PRIORITY_2, 0u);/sor1_w8(PRIORITY_2, 1u);/
soak|^\$[0-9A-F]* alone, .* a write 0011|s/psg(0xE7u);/psg(0xE6u);/
soak|^\$[0-9A-F]* alone, .* a read not made|s/if (s_io.z80_r8(s_io.ctx, Z80_EFFECT) != 0u) set(track, TAKEN);//
soak|^\$[0-9A-F]* while .* a write 4001|s/is(music, SPECIAL) ? 0x40u : 0u/0u/
soak|^\$[0-9A-F]* while .* work RAM F0A0|s/set(music, RESTS);/if (!is(music, TIED)) set(music, RESTS);/
soak|^\$A0 [0-9]* frames after |s/if (sor1_r8(FADE) == 0u \&\& !samples) volume_set(track, (uint8_t)(a +/if (!samples) volume_set(track, (uint8_t)(a +/
soak|^\$[0-9A-F]* under effects, |s/if (sor1_r8(PLAYING) == 0u) clear(track, ON);/if (sor1_r8(PLAYING) == 0u \&\& track < EFFECT_FM3) clear(track, ON);/
soak|^\$[0-9A-F]* mixed, .* work RAM F00C|s/slot < QUEUE + 3u/slot < QUEUE + 2u/
soak|^\$80, invalid, |s/(index & 0xFF00u) | request/request/
route|sound call .* a write to \$A04001|s/ym_part1(reg, 0xC0u);/ym_part1(reg, 0x80u);/
route|sound call .* a read not made, of \$A01FF6|s/if (s_io.z80_r8(s_io.ctx, Z80_EFFECT) == 0u) {/{/
route|^tick [0-9]*: [0-9]* work RAM and 0 VDP|s/FADE_FRAMES = 4u/FADE_FRAMES = 5u/
layer|a key write passed, or not, to channel|s/MUSIC_FM3 = 0xFFF0A0/MUSIC_FM3 = 0xFFF0A1/
layer|a key write passed, or not, to channel|s/MUSIC_FM4 = 0xFFF0D0/MUSIC_FM4 = 0xFFF0D1/
layer|the stream's level, at fade step|s/FADE = 0xFFF002/FADE = 0xFFF003/
layer|the stream's pause, at |s/PAUSED = 0xFFF007/PAUSED = 0xFFF008/
EOF
routes=${ROUTES:-$(sor1_routes)}
# shellcheck disable=SC2086
set -- $routes
first=$1
: > "$out/jobs"
n=0
while IFS='|' read -r job want expr; do
    n=$((n + 1))
    from=$snd
    [ "$job" != layer ] || from=$layer
    sed "$expr" "$from" > "$out/fault.c"
    cmp -s "$out/fault.c" "$from" && { echo "fault $n changes nothing: $expr" >&2; exit 1; }
    if [ "$job" = soak ]; then
        build_soak "$out/fault-$n" "$out/fault.c"
        echo "soak fault-$n" >> "$out/jobs"
    else
        if [ "$job" = layer ]; then build_sat "$out/fault-$n" "$out/fault.c"; else build_run "$out/fault-$n" "$out/fault.c"; fi
        echo "$first fault-$n" >> "$out/jobs"
    fi
done < "$out/faults"

cat > "$out/job.sh" <<'EOF'
#!/bin/sh
# soak|ROUTE [FAULT|sat-ROUTE sat|synth-ROUTE sat synth]: OUT/NAME.out, and OUT/NAME.ok on a pass; NAME is the second or the first
. tools/decomp/sor1_routes.sh
name=${2:-$1}
ulimit -t 3600 # native code that never yields
export LLVM_PROFILE_FILE="$OUT/$name.profraw"
if [ "$1" = soak ]; then
    "$OUT/$name" "$ROM" "$CORE" > "$OUT/$name.out" 2>&1 && : > "$OUT/$name.ok"
else
    rm -rf "${OUT:?}/run-$name"
    # shellcheck disable=SC2046
    SOUND_MODE=${4:-} SOUND_LOG="$OUT/$name.log" "$OUT/${3:-${2:-run}}" "$ROM" "$CORE" "research/m3.1b-routes/$1.txt" "$(sor1_console "$1")" "$OUT/run-$name" \
        $(sor1_hold "$1") > "$OUT/$name.out" 2>&1 && : > "$OUT/$name.ok"
    rm -rf "${OUT:?}/run-$name"
fi
EOF
export OUT="$out" ROM="$rom" CORE="$core"
{ echo soak; printf '%s\n' "$@"; for r in "$@"; do echo "$r sat-$r sat"; echo "$r synth-$r sat synth"; done; cat "$out/jobs"; } | xargs -P "${JOBS:-3}" -L 1 sh "$out/job.sh" || true

ok=1
[ -f "$out/soak.ok" ] || ok=0
grep -v '^ran ' "$out/soak.out" | sed 's/^/soak: /' >> "$report"
for r in "$@"; do
    if [ ! -f "$out/$r.ok" ] || ! tail -n 1 "$out/$r.out" | grep -q '^sound: [1-9][0-9]* calls, [1-9][0-9]* writes compared, 0 differ$'; then
        ok=0
    fi
    { # "0 driver calls" are the cartridge's driver on the native side
        echo "$r: $(tail -n 2 "$out/$r.out" | sed 's/, 0 driver calls//' | tr '\n' ';')"
        grep '^tick' "$out/$r.out" | sed 's/^/  /' || true
    } >> "$report"
done
for r in "$@"; do
    for mode in sat synth; do
        { [ -f "$out/$mode-$r.ok" ] && awk '/^answers/ { ok = $4 + 0 >= 200 * $5 } END { exit !ok }' "$out/$mode-$r.out"; } || ok=0
        echo "the Saturn's layer, $mode-$r: $(tail -n 2 "$out/$mode-$r.out" | tr '\n' ';')" >> "$report"
    done
done
n=0
while IFS='|' read -r job want expr; do
    n=$((n + 1))
    line=$(grep -m 1 -e "$want" "$out/fault-$n.out" || true)
    if [ ! -f "$out/fault-$n.ok" ] && [ -n "$line" ]; then
        echo "fault $n ($expr) rejected: $line" >> "$report"
    else
        ok=0
        echo "fault $n ($expr) NOT REJECTED: $(tail -n 1 "$out/fault-$n.out")" >> "$report"
    fi
done < "$out/faults"
rm -f "$out"/fault-*.profraw

xcrun llvm-profdata merge "$out"/*.profraw -o "$out/cov.profdata"
xcrun llvm-cov show "$out/soak" -object "$out/run" -instr-profile="$out/cov.profdata" "$snd" > "$out/coverage.txt"
./invenv.sh python - "$rom" "$out/soak.out" >> "$report" <<'EOF'
import re
import sys

from tools.decomp.m68k_decode import decode

rom = open(sys.argv[1], "rb").read()
ran = {int(pc, 16) for pc in re.findall(r"^ran \$(\w+)$", open(sys.argv[2]).read(), re.M)}
words = {a for pc in ran for a in range(pc, pc + decode(rom, pc).length, 2)}
print("the cartridge's driver, not run by the soak:")
start = None
for a in range(0x072914, 0x073C18, 2):
    out = a not in words and a < 0x073C16
    if out and start is None:
        start = a
    elif not out and start is not None:
        print(f"  ${start:06X}-${a - 1:06X}")
        start = None
EOF
{ echo "lines of $snd that no check ran:"; grep -E '^ *[0-9]+\| +0\|' "$out/coverage.txt" || echo "  none"; } >> "$report"
if [ "$ok" = 1 ]; then echo "sound run: PASS" >> "$report"; else echo "sound run: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
