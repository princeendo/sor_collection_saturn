#!/bin/sh
set -eu

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
mdrt_dir="$repo_dir/src/mdrt"
diag_dir="$repo_dir/saturn/diagnostic"
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104

# GAME (sor1 or sor2; default sor1) selects the cartridge. GAME=sor2 is the
# second game's route benchmark build (EXP-0048): its 2 MiB cartridge is read
# from the disc into the 4 MiB extended RAM cartridge (run Mednafen with
# -ss.cart extram4), the code is translated with sor2_aot_profile.txt, and
# PORT_BENCH=1 plays EXP-0042's route cut at frame 9,000 in six windows.
# NATIVES=1 (GAME=sor2 only) translates with --natives from
# src/native/sor2/sor2_natives.c, compiles every src/native/sor2/*.c in and
# installs the table for the interpreter.
game=${GAME:-sor1}
natives=${NATIVES:-0}
case "$game" in
    sor1)
        expected_sha="dd44f120446654bb91c448762f3e0cd0d9b034f35d0e3266a4dc34402ada95c0"
        default_rom=streets-of-rage-world.gen
        ;;
    sor2)
        expected_sha="4a314edbfee92282850fe95c4c764921916efd9d3c2277fdec2581279b1369b1"
        default_rom=streets-of-rage-2-usa.md
        ;;
    *)
        printf 'Unknown GAME: %s (sor1 or sor2)\n' "$game" >&2
        exit 2
        ;;
esac
case "$natives" in
    0) ;;
    1)
        if [ "$game" != sor2 ]; then
            printf 'NATIVES=1 needs GAME=sor2\n' >&2
            exit 2
        fi
        ;;
    *)
        printf 'Unknown NATIVES: %s (0 or 1)\n' "$natives" >&2
        exit 2
        ;;
esac
if [ "$game" = sor2 ]; then
    # The second game's route has its own six windows; its 9,000 records do
    # not fit the per-frame record space of BENCH_DUMP and BENCH_CARD.
    for switch in BENCH_HEAVY BENCH_DUMP BENCH_CARD BENCH_CCR_MATRIX; do
        eval "value=\${$switch:-0}"
        if [ "$value" = 1 ]; then
            printf 'GAME=sor2 does not take %s=1\n' "$switch" >&2
            exit 2
        fi
    done
fi

allow_custom=0
profile_wram=0
program=saturn-sor1
case "${1-}" in
    --allow-custom-rom)
        allow_custom=1
        shift
        ;;
    --profile-wram)
        if [ "$#" -ne 2 ]; then
            printf 'Usage: %s --profile-wram path/to/synthetic-rom.gen\n' "$0" >&2
            exit 2
        fi
        if [ "$game" != sor1 ]; then
            printf '%s needs GAME=sor1\n' "$1" >&2
            exit 2
        fi
        allow_custom=1
        profile_wram=1
        program=saturn-wram-frame
        shift
        ;;
esac

# PORT_BENCH=1 builds the scripted-route benchmark (EXP-0022).
port_bench=${PORT_BENCH:-0}
if [ "$game" = sor2 ]; then
    program=saturn-sor2
fi
if [ "$port_bench" = 1 ] && [ "$profile_wram" = 0 ]; then
    program=$program-bench
fi

# An experimental SoR2 route can supply its own C span and window tables.
# A checked run of that route needs the matching host-generated checks.
bench_route_inc=${BENCH_ROUTE_INC:-}
bench_check_inc=${BENCH_CHECK_INC:-}
if [ -n "$bench_route_inc" ]; then
    if [ "$game" != sor2 ] || [ "$port_bench" != 1 ] || [ ! -f "$bench_route_inc" ]; then
        printf 'BENCH_ROUTE_INC needs a readable route include, GAME=sor2 and PORT_BENCH=1\n' >&2
        exit 2
    fi
    if [ "${BENCH_CHECK:-0}" = 1 ] && [ ! -f "$bench_check_inc" ]; then
        printf 'The custom route needs a matching BENCH_CHECK_INC with BENCH_CHECK=1\n' >&2
        exit 2
    fi
elif [ -n "$bench_check_inc" ]; then
    printf 'BENCH_CHECK_INC needs BENCH_ROUTE_INC\n' >&2
    exit 2
fi

rom_path=${1:-"$repo_dir/local/inputs/$default_rom"}
if [ ! -f "$rom_path" ]; then
    printf 'Missing ROM file: %s\n' "$rom_path" >&2
    exit 2
fi
rom_abs=$(CDPATH='' cd -- "$(dirname -- "$rom_path")" && pwd)/$(basename -- "$rom_path")
rom_sha=$(shasum -a 256 "$rom_abs" | awk '{ print $1 }')
if [ "$allow_custom" -eq 0 ] && [ "$rom_sha" != "$expected_sha" ]; then
    printf 'Unexpected ROM SHA-256: %s (expected %s; pass --allow-custom-rom to override)\n' \
        "$rom_sha" "$expected_sha" >&2
    exit 2
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/$program.XXXXXX")
printf 'Build directory: %s\n' "$output_dir"

# TIMING (exact, bulk or transfer; default exact) selects the 68000 timing
# mode the code is translated for and the runtime runs in, and the work RAM
# checks of BENCH_CHECK=1 builds made in that mode (EXP-0035).
# PORT_SSHOFF=1 stops the unused slave SH-2 at boot (EXP-0035).
# PORT_SLAVE_CACHE=1 leaves it running Yaul's idle loop with its cache on
# (EXP-0055); use without PORT_SSHOFF. PORT_SLAVE_SLEEP=1 also parks it in
# SLEEP.
# SLAVE_SPRITES=1 (EXP-0081) builds the sprite list in one of three modes
# chosen at boot by MODE.BIN on the disc (written here with mode A; see
# tools/saturn/slave_mode.py for B and C); use without PORT_SSHOFF and
# PORT_SLAVE_CACHE. SLAVE_DELAY=N delays every seventh slave job by N
# FRT/128 ticks (verification only).
# BENCH_IRQ_TIME=1 times each SCU interrupt handler and prints the totals on
# the report (EXP-0084).
# DEBUG_INFO=1 builds the ELF with -g for line-level profiles; the BIN is the
# same (EXP-0091).
# CPU_ONCHIP=1 runs the master SH-2's cache in two-way mode and keeps the
# emulated CPU's state in the 2 KiB of on-chip RAM it frees (EXP-0085).
# BENCH_CCR=0..3 runs the route under one cache control register setting,
# BENCH_CCR_MATRIX=1 under all four in turn (EXP-0035, cache.md).
# BENCH_SAMPLE=1 adds the sampling profiler (EXP-0035). Its function map is
# written from the image's own symbols: the image is linked with a map of
# padding entries, the map is written from that link's symbols
# (tools/saturn/sample_map.py inc), the image is linked again, and the build
# fails unless the second link's symbols give the same map (check).
# BENCH_SAMPLE_FROM=N BENCH_SAMPLE_TO=M sample frames N+1 to M instead of the
# last window (EXP-0067); read the histogram from a save state with
# tools/saturn/sample_profile.py. BENCH_SAMPLE_SPIKE=N with them keeps only
# the samples of frames whose step plus presentation took more than N ticks
# (EXP-0071). BENCH_STOP_FRAME=N holds guest frame N on the display and
# steps no further, for a picture (EXP-0097).
# RENDER=native (SoR2 only; its default since EXP-0099) draws through the
# Saturn renderer (sor2_render.c): the per-frame tables, palette and column
# scroll from the take hook; RENDER=emulated (the other games' default)
# converts from the guest VRAM (render_default.sh).
. "$source_dir/render_default.sh"
render=$(render_default "$game" "${RENDER:-}") || exit 1
timing=${TIMING:-exact}
case "$timing" in
    exact) mdrt_timing=0; check_inc=bench_check.inc ;;
    bulk) mdrt_timing=1; check_inc=bench_check_bulk.inc ;;
    transfer) mdrt_timing=2; check_inc=bench_check_transfer.inc ;;
    *)
        printf 'Unknown TIMING: %s (exact, bulk or transfer)\n' "$timing" >&2
        exit 2
        ;;
esac
# BENCH_HEAVY=1 (with BENCH_COMBAT=1) plays the 5,400-frame heavy route
# (EXP-0038, route_parity.sh --heavy) and checks it against the heavy
# route's tables. There is no bulk-mode heavy table.
bench_heavy=${BENCH_HEAVY:-0}
if [ "$bench_heavy" = 1 ]; then
    case "$timing" in
        exact) check_inc=bench_check_heavy.inc ;;
        transfer) check_inc=bench_check_heavy_transfer.inc ;;
        bulk)
            if [ "${BENCH_CHECK:-0}" = 1 ]; then
                printf 'BENCH_HEAVY=1 has no work RAM checks for TIMING=bulk: build without BENCH_CHECK=1 or use exact or transfer\n' >&2
                exit 2
            fi
            ;;
    esac
fi
case "${BENCH_CCR-}" in
    '' | 0 | 1 | 2 | 3) ;;
    *)
        printf 'Unknown BENCH_CCR: %s (0, 1, 2 or 3)\n' "$BENCH_CCR" >&2
        exit 2
        ;;
esac
# BENCH_CHAOS=1 or 2 builds a chaos bench for emulator runs only (EXP-0041):
# the sampler's interrupt at a varying period through the whole route, and
# with 2 the SCU wrappers' MACH/MACL restore replaced by junk. It implies
# BENCH_SAMPLE=1; main.c refuses it without PORT_BENCH=1 and BENCH_CHECK=1.
bench_sample=${BENCH_SAMPLE:-0}
case "${BENCH_CHAOS-}" in
    '') ;;
    1 | 2) bench_sample=1 ;;
    *)
        printf 'Unknown BENCH_CHAOS: %s (1 or 2)\n' "$BENCH_CHAOS" >&2
        exit 2
        ;;
esac

# BENCH_FRAMES=1 (second game, emulator runs only, EXP-0067) records every
# frame's step, conversion and whole-frame ticks and its refreshes in the
# RAM cartridge's spare upper 2 MiB. Run with MEDNAFEN_ARGS containing
# `-autosave 1`; tools/saturn/frame_records.py reads the save state.
if [ "${BENCH_FRAMES:-0}" = 1 ] && [ "$game" != sor2 ]; then
    printf 'BENCH_FRAMES=1 needs GAME=sor2 (its records go in the RAM cartridge)\n' >&2
    exit 2
fi
# VRAM_HIGH (second game; default 1 there, 0 keeps the EXP-0068 layout) keeps the guest VRAM in High WRAM instead of
# Low WRAM, moves the video mirror to 0x00200000 and gives the cold
# translated code 0x00229000-0x00300000 with 3,000 instructions hot (EXP-0069).
if [ "$game" = sor2 ]; then
    vram_high=${VRAM_HIGH:-1}
else
    vram_high=${VRAM_HIGH:-0}
fi
if [ "$vram_high" = 1 ] && [ "$game" != sor2 ]; then
    printf 'VRAM_HIGH=1 needs GAME=sor2\n' >&2
    exit 2
fi
# BENCH_CARD=1 writes the report, per-frame records and (with BENCH_SAMPLE)
# the histogram to the Satiator's SD card after the report is shown
# (EXP-0035, Task 12b). The file's first line names the image, IMAGE_NAME
# (default bench; letters, digits, '.', '_' and '-'), and the switches that
# are on.
bench_card=${BENCH_CARD:-0}
bench_card_id=
if [ "$bench_card" = 1 ]; then
    if [ "$port_bench" != 1 ] || [ "$profile_wram" = 1 ]; then
        printf 'BENCH_CARD=1 needs PORT_BENCH=1\n' >&2
        exit 2
    fi
    if [ "${BENCH_DUMP:-0}" = 1 ]; then
        printf 'BENCH_CARD=1 cannot be combined with BENCH_DUMP=1\n' >&2
        exit 2
    fi
    image_name=${IMAGE_NAME:-bench}
    case "$image_name" in
        '' | *[!A-Za-z0-9._-]*)
            printf 'IMAGE_NAME may hold only letters, digits, ".", "_" and "-": %s\n' \
                "$image_name" >&2
            exit 2
            ;;
    esac
    card_flags=
    for switch in PORT_BENCH BENCH_PACED BENCH_COMBAT BENCH_CHECK BENCH_VERIFY BENCH_SAMPLE \
        BENCH_CCR_MATRIX MDRT_PROFILE VIDEO_FULL_SYNC PORT_SSHOFF PORT_SLAVE_CACHE BENCH_CARD BENCH_HEAVY; do
        eval "value=\${$switch:-0}"
        if [ "$value" = 1 ]; then
            card_flags="$card_flags,$switch"
        fi
    done
    if [ -n "${BENCH_CCR-}" ]; then card_flags="$card_flags,BENCH_CCR=$BENCH_CCR"; fi
    if [ "$timing" != exact ]; then card_flags="$card_flags,TIMING=$timing"; fi
    if [ -n "${SOUND-}" ]; then card_flags="$card_flags,SOUND=$SOUND"; fi
    if [ -n "${PACING-}" ]; then card_flags="$card_flags,PACING=$PACING"; fi
    if [ -n "${AOT_MAX_INSNS-}" ]; then card_flags="$card_flags,AOT_MAX_INSNS=$AOT_MAX_INSNS"; fi
    if [ -n "${AOT_OPT-}" ]; then card_flags="$card_flags,AOT_OPT=$AOT_OPT"; fi
    if [ -n "${AOT_SPLIT-}" ]; then card_flags="$card_flags,AOT_SPLIT=$AOT_SPLIT"; fi
    if [ -n "${AOT_HOT_INSNS-}" ]; then card_flags="$card_flags,AOT_HOT_INSNS=$AOT_HOT_INSNS"; fi
    bench_card_id="$image_name ${card_flags#,}"
    printf 'Card file ID: %s\n' "$bench_card_id"
fi
# The second game's tables come from tools/saturn/sor2_bench_check.sh.
if [ "$game" = sor2 ]; then
    if [ "$natives" = 1 ]; then
        check_inc=bench_check_sor2_${timing}_natives.inc
    else
        check_inc=bench_check_sor2_$timing.inc
    fi
fi
if [ "${BENCH_CHECK:-0}" = 1 ] && [ -z "$bench_check_inc" ] && [ ! -f "$source_dir/$check_inc" ]; then
    printf 'Missing work RAM checks for TIMING=%s: %s\n' "$timing" "$source_dir/$check_inc" >&2
    exit 2
fi

# The program image must fit in High WRAM; the cartridge image is read from
# the disc into Low WRAM at boot (EXP-0022). Cold translated code goes to
# Low WRAM too (EXP-0066): the code is emitted hottest first, and blocks
# after the first AOT_HOT_INSNS instructions go into cold regions, linked at
# a Low WRAM address (saturn/port/aot_cold.x), written to the disc as
# COLD.BIN and loaded at boot. The second game's cold code takes the 512 KiB
# above 0x00280000, which stages the cartridge only during boot; the first
# game's the 92 KiB between the sampler's region totals and the card text
# (main.c). AOT_MAX_INSNS is the translation budget. Defaults: the second
# game 9,000 instructions, 4,000 hot (EXP-0068: with the whole-game profile
# 3,000 hot overflows the 512 KiB; 9,000 cover 98.6% of the whole game's
# executed 68000 instructions; with VRAM_HIGH 12,000, 3,000 hot, since
# EXP-0096); the first game 6,000, 5,500 hot
# (its bulk and transfer check tables were made with 6,000). AOT_SPLIT=0
# keeps all of it in High WRAM, as before, with a default budget of 6,000.
aot_split=${AOT_SPLIT:-1}
if [ "$profile_wram" = 1 ]; then
    aot_split=0
fi
aot_cold_addr=
aot_cold_limit=
case "$aot_split" in
    0) aot_max_insns=${AOT_MAX_INSNS:-6000} ;;
    1)
        if [ "$game" = sor2 ] && [ "$vram_high" = 1 ]; then
            # EXP-0069: the guest VRAM in High WRAM and the video mirror at
            # 0x00200000 leave 0x00229000-0x00300000 (860 KiB, above the
            # sampler's area) for cold code, so fewer instructions need to
            # stay hot. EXP-0096: 12,000 (9,000 cold, 830 KiB) still fits
            # below 0x00300000 and translates most of what ran interpreted.
            aot_max_insns=${AOT_MAX_INSNS:-12000}
            aot_hot_insns=${AOT_HOT_INSNS:-3000}
            aot_cold_addr=0x00229000
            aot_cold_limit=0x00300000
        elif [ "$game" = sor2 ]; then
            aot_max_insns=${AOT_MAX_INSNS:-9000}
            aot_hot_insns=${AOT_HOT_INSNS:-4000}
            aot_cold_addr=0x00280000
            aot_cold_limit=0x00300000
        else
            aot_max_insns=${AOT_MAX_INSNS:-6000}
            aot_hot_insns=${AOT_HOT_INSNS:-5500}
            aot_cold_addr=0x00229000
            aot_cold_limit=0x00240000
        fi
        ;;
    *)
        printf 'Unknown AOT_SPLIT: %s (0 or 1)\n' "$aot_split" >&2
        exit 2
        ;;
esac
# Entry points profiled on the host route put the translation budget on
# the code the game runs (EXP-0022).
aot_profile="$source_dir/${game}_aot_profile.txt"
if [ "$game" = sor2 ] && [ "$natives" = 1 ]; then
    aot_profile="$source_dir/sor2_aot_profile_natives.txt"
fi
if [ -n "${AOT_PROFILE:-}" ]; then
    aot_profile=$AOT_PROFILE
elif [ "$allow_custom" -eq 1 ]; then
    aot_profile=""
fi
set --
if [ -n "$aot_profile" ]; then
    set -- --profile "$aot_profile"
fi
if [ "$timing" = transfer ]; then
    "$repo_dir/invenv.sh" python -m tools.m68k.test_points "$rom_abs" "$@" \
        > "$output_dir/test_points.c"
fi
if [ "$natives" = 1 ]; then
    "$repo_dir/invenv.sh" python -m tools.m68k.native_list \
        "$repo_dir/src/native/sor2/sor2_natives.c" > "$output_dir/natives.txt"
    set -- "$@" --natives "$output_dir/natives.txt"
fi
if [ -n "$aot_cold_addr" ]; then
    set -- "$@" --hot-insns "$aot_hot_insns"
fi
# AOT_PROFILE overrides the route's default profile for both tools.
"$repo_dir/invenv.sh" python -m tools.m68k.aot_recomp \
    "$rom_abs" "$output_dir/aot_gen.c" --max-insns "$aot_max_insns" --timing "$timing" "$@"
if [ -n "$bench_route_inc" ]; then
    cp "$bench_route_inc" "$output_dir/bench_route.inc"
fi
if [ -n "$bench_check_inc" ]; then
    cp "$bench_check_inc" "$output_dir/bench_check.inc"
fi
# AOT_RESTRICT=1 declares each translated region's CPU pointer restrict
# (EXP-0086 probe): work RAM stores then cannot clobber the CPU state, so
# GCC may keep 68000 registers in SH-2 registers between them.
if [ "${AOT_RESTRICT:-0}" = 1 ]; then
    sed -i.bak 's/static uint32_t \(rgn_[0-9]*\)(m68k_t \*cpu,/static uint32_t \1(m68k_t *restrict cpu,/' \
        "$output_dir/aot_gen.c"
    rm -f "$output_dir/aot_gen.c.bak"
    grep -q 'm68k_t \*restrict cpu' "$output_dir/aot_gen.c" || {
        printf 'AOT_RESTRICT: no region signature changed\n' >&2
        exit 1
    }
fi
# AOT_OPT=Os compiles the translated code for size (EXP-0023 experiment).
if [ "${AOT_OPT:-}" = Os ]; then
    sed -i.bak 's/#pragma GCC optimize ("no-reorder-blocks")/#pragma GCC optimize ("Os")/' \
        "$output_dir/aot_gen.c"
    rm -f "$output_dir/aot_gen.c.bak"
fi

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$source_dir,target=/src,readonly" \
    --mount "type=bind,source=$mdrt_dir,target=/mdrt,readonly" \
    --mount "type=bind,source=$repo_dir/src/audio,target=/audio,readonly" \
    --mount "type=bind,source=$repo_dir/src/native,target=/native,readonly" \
    --mount "type=bind,source=$diag_dir,target=/diag,readonly" \
    --mount "type=bind,source=$rom_abs,target=/rom.bin,readonly" \
    --mount "type=bind,source=$repo_dir/tools/saturn/sample_map.py,target=/tools/sample_map.py,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/card,target=/card,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/vendor/libsatiator,target=/libsat,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_BUILD_ROOT=/work --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/diag/xorriso-fixed-dates.sh \
    --env PROFILE_WRAM="$profile_wram" --env PROGRAM="$program" \
    --env PORT_BENCH="$port_bench" --env VIDEO_FULL_SYNC="${VIDEO_FULL_SYNC:-0}" \
    --env MDRT_PROFILE="${MDRT_PROFILE:-0}" \
    --env BENCH_COMBAT="${BENCH_COMBAT:-0}" --env BENCH_HEAVY="$bench_heavy" \
    --env BENCH_DUMP="${BENCH_DUMP:-0}" \
    --env BENCH_PACED="${BENCH_PACED:-0}" --env PACING="${PACING:-}" \
    --env BENCH_IRQ_TIME="${BENCH_IRQ_TIME:-0}" --env DEBUG_INFO="${DEBUG_INFO:-0}" \
    --env CPU_ONCHIP="${CPU_ONCHIP:-0}" \
    --env SOUND="${SOUND:-}" \
    --env BENCH_VERIFY="${BENCH_VERIFY:-0}" --env BENCH_FRAMES="${BENCH_FRAMES:-0}" --env VRAM_HIGH="$vram_high" --env BENCH_CHECK="${BENCH_CHECK:-0}" \
    --env MDRT_TIMING="$mdrt_timing" --env CHECK_INC="$check_inc" \
    --env PORT_SSHOFF="${PORT_SSHOFF:-0}" --env PORT_SLAVE_CACHE="${PORT_SLAVE_CACHE:-0}" \
    --env PORT_SLAVE_SLEEP="${PORT_SLAVE_SLEEP:-0}" \
    --env SLAVE_SPRITES="${SLAVE_SPRITES:-0}" --env SLAVE_DELAY="${SLAVE_DELAY:-}" \
    --env BENCH_SAMPLE="$bench_sample" \
    --env BENCH_SAMPLE_FROM="${BENCH_SAMPLE_FROM:-}" --env BENCH_SAMPLE_TO="${BENCH_SAMPLE_TO:-}" \
    --env BENCH_SAMPLE_SPIKE="${BENCH_SAMPLE_SPIKE:-}" \
    --env BENCH_STOP_FRAME="${BENCH_STOP_FRAME:-}" \
    --env BENCH_CHAOS="${BENCH_CHAOS-}" \
    --env BENCH_CCR="${BENCH_CCR-}" --env BENCH_CCR_MATRIX="${BENCH_CCR_MATRIX:-0}" \
    --env BENCH_CARD="$bench_card" --env BENCH_CARD_ID="$bench_card_id" \
    --env GAME="$game" --env NATIVES="$natives" --env RENDER="$render" \
    --env AOT_COLD_ADDR="$aot_cold_addr" --env AOT_COLD_LIMIT="$aot_cold_limit" \
    "$sdk_image" /bin/sh -ec '
        cp /src/Makefile /src/main.c /src/saturn_video.h /src/saturn_video.c /src/aot_cold.x /src/sor2_render.h /src/sor2_render.c .
        if [ ! -f bench_check.inc ] && [ -f "/src/$CHECK_INC" ]; then
            cp "/src/$CHECK_INC" bench_check.inc
        fi
        cp /src/saturn_sound.h /src/saturn_sound.c /audio/ym_scsp.h /audio/ym_scsp.c /audio/scsp_seq68k.inc .
        if [ "$PROFILE_WRAM" = 1 ]; then
            cp /src/frame_timing.c .
        fi
        if [ "$BENCH_SAMPLE" = 1 ]; then
            cp /src/sampler.h /src/sampler.c .
            python3 -I /tools/sample_map.py inc /dev/null > sampler_map.inc
        fi
        if [ "$BENCH_CARD" = 1 ]; then
            mkdir -p card vendor/libsatiator
            cp /card/card_write.h /card/card_write.c /card/card_text.h /card/card_text.c \
                /card/card_bench.h /card/card_bench.c /card/satiator_os.c card/
            cp /libsat/satiator.h /libsat/satiator.c vendor/libsatiator/
        fi
        if [ "$NATIVES" = 1 ]; then
            # Every routine file: the Makefile compiles native/sor2/*.c.
            mkdir -p native/sor2
            cp /native/native.h native/
            cp /native/sor2/*.h /native/sor2/*.c native/sor2/
        fi
        cp /mdrt/mdrt_profile.h /mdrt/m68k.h /mdrt/m68k.c /mdrt/m68k_aot.h /mdrt/md_vdp.h /mdrt/md_vdp.c /mdrt/md_bus.h /mdrt/md_bus.c /mdrt/md_dac.h /mdrt/md_dac.c .
        cp /rom.bin ./rom.bin
        if [ "$PROFILE_WRAM" != 1 ]; then
            # The game reads the cartridge image from the disc at boot.
            mkdir -p cd
            cp /rom.bin cd/ROM.BIN
            if [ "$SLAVE_SPRITES" = 1 ]; then
                # One sector: the magic, then the mode byte (EXP-0081).
                { printf "SLVMODE=A"; head -c 2039 /dev/zero; } > cd/MODE.BIN
            fi
        fi
        make build NOCOLOR=1
        if [ "$BENCH_SAMPLE" = 1 ]; then
            nm="$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm"
            "$nm" -n "build/$PROGRAM.elf" > sampler.nm
            python3 -I /tools/sample_map.py inc sampler.nm > sampler_map.inc
            rm -f build/*sampler.o
            make build NOCOLOR=1
            "$nm" -n "build/$PROGRAM.elf" > sampler.nm
            python3 -I /tools/sample_map.py check sampler.nm sampler_map.inc
            echo "Sampler map matches the second link"
        fi
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A "build/$PROGRAM.elf"
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-readelf" -l "build/$PROGRAM.elf"
        # Fail unless High WRAM sections end at least 32 KiB below 0x06100000:
        # the linker does not check, and Yaul needs heap space after .bss
        # (an image at the limit did not boot; one with 1.6 KiB left hung).
        "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d "build/$PROGRAM.elf" | awk '"'"'
            $3 >= 100663296 && $3 < 101711872 { end = $3 + $2; if (end > max) max = end }
            END {
                printf "High WRAM end: 0x%08X (limit 0x060F8000)\n", max
                if (max > 101679104) { print "High WRAM overflow" > "/dev/stderr"; exit 1 }
            }'"'"' 
        if [ -n "$AOT_COLD_ADDR" ]; then
            # The cold code (EXP-0066): where it is, and where the regions are.
            "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-size" -A -d "build/$PROGRAM.elf" | awk '"'"'
                $1 == ".aot_cold" { printf "Low WRAM cold code: 0x%08X-0x%08X (%d bytes)\n", $3, $3 + $2, $2 }'"'"'
            "$YAUL_INSTALL_ROOT/bin/sh2eb-elf-nm" "build/$PROGRAM.elf" | awk -v lo="$AOT_COLD_ADDR" -v hi="$AOT_COLD_LIMIT" '"'"'
                function hex(s,   i, v, c) { v = 0; s = tolower(s); sub(/^0x/, "", s)
                    for (i = 1; i <= length(s); i++) { c = index("0123456789abcdef", substr(s, i, 1)) - 1; v = v * 16 + c }
                    return v }
                $3 ~ /^_rgn_[0-9]+/ { a = hex($1); if (a >= hex(lo) && a < hex(hi)) cold++; else hot++ }
                END { printf "Translated regions: %d in High WRAM, %d in Low WRAM\n", hot, cold }'"'"'
        fi
        rm -f ./rom.bin
    '

cd "$output_dir"
shasum -a 256 "$program.cue" "$program.iso" > SHA256SUMS
cat SHA256SUMS

cd "$repo_dir"
"$repo_dir/invenv.sh" python -m tools.disc.iso_to_bin \
    "$output_dir/$program.iso" "$output_dir/satiator"
