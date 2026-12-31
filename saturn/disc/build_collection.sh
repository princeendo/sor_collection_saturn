#!/bin/sh
# Build the M0 collection test disc (master plan §2.2, M0.2): LAUNCHER.BIN
# (also 1ST_READ.BIN), native SOR1/2.BIN, stub SOR3.BIN and MANIFEST.BIN, as an ISO/CUE
# and a Satiator MODE1/2352 BIN/CUE, in the pinned Yaul image.
#
# Usage: saturn/disc/build_collection.sh [LABEL]
#
# Test knobs (environment; a plain build sets none):
#   PAD_SCRIPT=FILE      compile the §5.2 two-player input script into every
#                        executable (tools/saturn/pad_script.py). LAUNCHER.BIN is
#                        then the text shelf, where the first A starts a game
#   PAD_SHELF=1          with PAD_SCRIPT: the script drives the 3D shelf (M1.2),
#                        which every build without PAD_SCRIPT shows
#   FAULT_LAUNCHER=n     the launcher's first n staged-image CRC checks fail
#   FAULT_GAME=n         each stub game's first n CRC checks fail
#   BUP_SEED=1|2         the launcher writes a foreign save (1), and fills
#                        Backup RAM until SOR_COLL_01 no longer fits (2)
#   FOOTPRINT_OVERFLOW=n add an n-byte .bss array to SOR2.BIN; the link must
#                        fail (negative test of footprint.x)
#   IMAGE_PAD=n          n bytes of a checkable pattern in the image of the stub
#                        IMAGE_PAD_GAME (sor1, sor2 or sor3, the default), SOR1's
#                        and SOR3's without their 416 KiB g_core_pak (M4.2a). A
#                        stub checks its own image at its start (sat_diag self_*)
#   EXTRA_CFLAGS_ALL=... extra compiler flags for every executable (experiments);
#                        -DSAT_BOOT_TRACE: boot stage colours for a console
#                        diagnosis; -DSAT_CD_DIRTY_TEST: a misrouted CD filter
#                        before the reset (both sat_hw.h / sat_hw.c, EXP-0101)
#                        -DSAT_CD_LOG=n, -DSAT_CD_TEST: a list of the CD's
#                        plays, and plays of the music that are refused, fall
#                        silent or end short (sat_cd.c, EXP-0103)
#   LINK_LAYOUT=yaul     link with the pinned yaul.x instead of sor.x: the
#                        game BINs then carry .bss and fail the 400 KiB cap
#   AUDIO_DIR=DIR        put DIR/AUDIO/*.ADP and DIR/SOR2/SFX.PAK on the disc
#                        (and DIR/SOR1, SOR2, SOR2J, SOR3 *.PAK)
#                        (tools/pack/render_bgm_streams.py, tools/pack/sfx_pak.py;
#                        untracked, from the user's ROM). Without it the games
#                        run Streamed mode with no stream and no SFX bank.
#                        (the 3D shelf offers only games that are the native
#                        program and have all their packs on the disc)
#   ART_DIR=DIR          the folder of your own covers and gallery pages
#                        (default local/art, which may be absent; a folder
#                        named here may not; layout in assets/launcher/README.md)
#   SOR1_PACKS=1         run tools/pack/pack_sor1.py and put /SOR1/*.PAK on the disc
#                        (M3.1c), and check that AUDIO_DIR gave an .ADP for
#                        every SoR1 music request; a failure stops the build
#   SOR2_PACKS=1         run tools/pack/pack_sor2.py on local/inputs/ and put
#                        /SOR2/*.PAK on the disc (M2.1b), and check that
#                        AUDIO_DIR gave an .ADP for every SoR2 music request;
#                        a failed budget or stream check fails the build
#                        unless PACK_ALLOW_FAIL=1
#                        With the JP/EU cartridge present, its packs go to
#                        /SOR2J too (M2.3-region; SOR2.BIN opens them for
#                        SOR2_JP and SOR2_EU). Either cartridge alone is
#                        enough: with JP/EU only the image comes from
#                        tools/pack/sor2_jpeu_recipe.json, there is no
#                        /SOR2 and SOR2_EDITION defaults to 3.
#   SOR3_PACKS=1         run tools/pack/pack_sor3.py and put /SOR3/*.PAK on the disc
#                        (M4.1e-packs), for whichever of the three cartridges are
#                        there; verify_sor3_packs.py reads them back, and AUDIO_DIR
#                        must have given an .ADP for every SoR3 music request. A
#                        failure stops the build. The launcher's Sound Room plays
#                        SFX.PAK and the songs; SOR3.BIN is a stub that reads none
#                        of it (with PACK_GAME=3 SFX.PAK and AUDIO_TRACK).
#                        *_ALL.PAK are for its late reads
#   SOR_INPUTS=DIR       the inputs folder instead of local/inputs/ (in the
#                        repository; a test uses one cartridge's links)
#   PAD_PROFILE=n        verification: a scripted run's port profile (0 QoL,
#                        1 Classic, the default; sat_pad.h)
#                        This and the next three act on the text shelf only
#   START_STAGE=n        verification: the launcher starts games at stage n
#                        (2-8; boot_handoff_t.start_stage, M2.3-user)
#   VIDEO_HZ=n           verification: the launcher hands games video_hz n
#                        (1: 50 logic ticks a second; SoR1 USA and SoR2 Europe only)
#   SOR2_EDITION=n       verification: the launcher starts SoR2 as edition n
#                        (3 SOR2_JP, 7 SOR2_EU)
#   SOR1_EDITION=n       verification: the launcher starts SoR1 as edition n
#                        (1 SOR1_JP)
#   PACK_ARGS=...        extra pack_sor2.py options (its test knobs:
#                        --data-align, --player-art worst, --grow)
#   SOR1_SLICE=0         SOR1.BIN is the M0 stub. The default (1, M3.3-emulator) is
#                        the native game (src/sor1/saturn/sor1_sat_main.c), which
#                        needs its packs on the disc (SOR1_PACKS=1, or AUDIO_DIR
#                        holding SOR1/*.PAK). SOR1_ROUTE, SOR1_ROUTE_TICKS,
#                        SOR1_STOP_TICK, SOR1_HOLD_LIFE and SOR1_END_MARK are the
#                        SOR2_* ones below for it; SOR1_LOST_TICKS="n n" are
#                        ticks whose logic the reference lost (D-140);
#                        SOR1_LATE_TABLE=n lists its late frames, up to n;
#                        SOR1_SHOW_TICKS="n n" are ticks whose picture is held;
#                        SOR1_SYNTH=1 boots in Synthesized mode
#   PAK_CHECK=1          SOR2.BIN loads every pack into its region and checks
#                        it at its first boot (needs SOR2_PACKS=1)
#   PACK_GAME=1          the stub that streams AUDIO_TRACK and runs PAK_CHECK is
#                        SOR1.BIN, not SOR2.BIN (M3.1c; default 2); needs SOR1_SLICE=0
#   PACK_GAME=3          that stub is SOR3.BIN: it streams AUDIO_TRACK, and has no
#                        PAK_CHECK (M4.1g); needs SOR3_PACKS=1, or AUDIO_DIR with
#                        SOR3/SFX.PAK
#   AUDIO_TRACK=NAME     the .ADP SOR2.BIN streams (default S2_00.ADP)
#   AUDIO_BENCH=n        each game first decodes n samples flat out and
#                        records the 68EC000's time (M0.3 decode cost)
#   AUDIO_FAULT_HEAD=1   loop-head loads overrun into the FIFO (negative test
#                        of the guard on the FIFO's first 64 bytes, 0x68000-0x6803F)
#   SOR2_SLICE=0         SOR2.BIN is the M0 stub (the M0/M2.1b gates). The
#                        default (1, M2.3-verify) is the native game
#                        (src/sor2/saturn/sor2_sat_main.c, no 68000 code),
#                        which needs its packs on the disc (SOR2_PACKS=1, or
#                        AUDIO_DIR holding SOR2/*.PAK)
#   SLICE_TRACKS="S2_00 ..."  the stream check covers only these .ADP (an
#                        AUDIO_DIR without all 26; default: all of them)
#   SOR2_ROUTE=FILE      (slice) the slice's pads come from FILE, a route in
#                        run_mdrt's script format (tools/saturn/pad_script.py),
#                        compiled into SOR2.BIN: both ports, tick k + 1 at
#                        frame k (sor2_sat_main.c). SOR2_ROUTE_TICKS=N keeps
#                        its first N ticks. The launcher still needs
#                        PAD_SCRIPT to start SOR2 (gates/m22b_launch.pad)
#   SOR2_STOP_TICK=T     (slice) hold at frame T after its logic: the work
#                        RAM of the reference's tick T and its picture stay
#                        (tools/saturn/sor2_slice_probe.py reads them)
#   SOR2_P1=n, SOR2_P2=n (slice) player packs: 0 AXEL, 1 MAX, 2 BLAZE, 3 SKATE
#   SOR2_SYNTH=1         (slice) boot in Synthesized audio mode (M2.3-audio
#                        step 4; the launcher's choice arrives in step 5)
#   SOR2_SWITCH=F1,F2    (slice) toggle the audio mode at those frames
#                        (M2.3-audio step 5's switch test)
#   SOR2_HOLD_LIFE=1     (slice) run_mdrt --hold-life's life hold, for the
#                        bot routes recorded with it (2p-ab-brawl.txt)
#   SOR2_LOG_BYTE=0xADDR (slice) the frame log keeps this work RAM byte per
#                        frame instead of the mode (a counter to compare with
#                        run_mdrt --frame-extra)
#   SOR2_END_MARK=1      (slice) emulator runs only: on holding at the stop tick
#                        or halting, the slice marks the end of its backup RAM
#                        so tools/saturn/sor2_slice_run.sh can end the run at
#                        once (it overwrites backup RAM: not for a console)
#   SOR2_CART_PACKS=1    (slice) verification only: the other stages' packs
#                        go to a 4 MiB RAM cartridge, all open (picture checks
#                        past Stage 1; run with SS_CART=extram4)
#   SOR2_SPRITE_MODE=n   (slice) 1 Original (Genesis line limits), 0 Smooth,
#                        whatever boot_handoff_t.sprite_mode says
#
# Prints the build directory; it holds the images, SHA256SUMS, each
# executable's .map/.sym, and footprint.txt (__end and size per executable).
set -eu
SOR2_SLICE=${SOR2_SLICE-1}
[ "$SOR2_SLICE" = 1 ] || SOR2_SLICE= # empty: the stub (the checks below test -n)
if [ -n "$SOR2_SLICE" ] && [ -z "${SOR2_PACKS-}" ] && ! ls "${AUDIO_DIR:-/nonexistent}"/SOR2/*.PAK > /dev/null 2>&1; then
    echo "the native SOR2.BIN needs its packs: SOR2_PACKS=1 or AUDIO_DIR with SOR2/*.PAK (SOR2_SLICE=0: the stub)" >&2
    exit 1
fi
SOR1_SLICE=${SOR1_SLICE-1}
[ "$SOR1_SLICE" = 1 ] || SOR1_SLICE=0
if [ "$SOR1_SLICE" = 1 ] && [ -z "${SOR1_PACKS-}" ] && ! ls "${AUDIO_DIR:-/nonexistent}"/SOR1/*.PAK > /dev/null 2>&1; then
    echo "the native SOR1.BIN needs its packs: SOR1_PACKS=1 or AUDIO_DIR with SOR1/*.PAK (SOR1_SLICE=0: the stub)" >&2
    exit 1
fi
if [ -n "${IMAGE_PAD-}" ]; then
    case "${IMAGE_PAD_GAME:=sor3}:$SOR1_SLICE:${SOR2_SLICE:-0}" in
    sor3:* | sor1:0:* | sor2:*:0) ;;
    *) echo "IMAGE_PAD pads a stub: IMAGE_PAD_GAME is sor3, sor1 with SOR1_SLICE=0 or sor2 with SOR2_SLICE=0" >&2; exit 1 ;;
    esac
fi

source_dir=$(CDPATH='' cd -- "$(dirname -- "$0")" && pwd)
repo_dir=$(CDPATH='' cd -- "$source_dir/../.." && pwd)
sdk_image=docker.io/ijacquez/yaul@sha256:68f7dc6fe3997e84941cc058bbde03c9dd2c79baf66491d502975a57285e9104
label=${1:-collection}
program=sor-collection

# Taken from the caller's folder, as AUDIO_DIR is: the packer runs in $repo_dir.
art_dir=
if [ -n "${ART_DIR-}" ]; then
    art_dir=$(CDPATH='' cd -- "$ART_DIR" 2> /dev/null && pwd) || { echo "ART_DIR: no such folder: $ART_DIR" >&2; exit 1; }
fi

mkdir -p "$repo_dir/build"
output_dir=$(mktemp -d "$repo_dir/build/$label.XXXXXX")
printf 'Build directory: %s\n' "$output_dir" >&2

gen_dir="$output_dir/gen"
mkdir -p "$gen_dir"
mkdir -p "$output_dir/audio"
if [ -n "${AUDIO_DIR-}" ]; then
    for dir in AUDIO SOR1 SOR2 SOR2J SOR3; do
        for f in "$AUDIO_DIR/$dir"/*.ADP "$AUDIO_DIR/$dir"/*.PAK; do
            [ -f "$f" ] || continue
            mkdir -p "$output_dir/audio/$dir"
            cp "$f" "$output_dir/audio/$dir/"
        done
    done
fi
# The launcher's covers, font and icons, and any gallery pages (M1.1).
(cd "$repo_dir" && ./invenv.sh python -m tools.pack.pack_gallery "$output_dir/audio/GALLERY" \
    ${art_dir:+--art "$art_dir"}) >&2
if [ -n "${SOR2_PACKS-}" ]; then
    jp_work="$output_dir/jp-work"
    mkdir -p "$jp_work"
    roms=$(cd "$repo_dir" && ./invenv.sh python -c 'import sys; from pathlib import Path
from tools.pack import pack_sor2
us, jp = pack_sor2.find_roms(Path(sys.argv[1])); print(us or ""); print(jp or "")' "$jp_work")
    us_rom=$(printf '%s\n' "$roms" | sed -n 1p)
    jp_rom=$(printf '%s\n' "$roms" | sed -n 2p)
    [ -n "$us_rom$jp_rom" ] || { echo "SOR2_PACKS=1: no SoR2 cartridge in local/inputs/" >&2; exit 1; }
    if [ -n "$us_rom" ]; then
        if ! "$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$output_dir/packs" --rom "$us_rom" \
                ${jp_rom:+--jp "$jp_rom"} --work "$output_dir/pack-work" ${PACK_ARGS-} >&2; then
            [ -n "${PACK_ALLOW_FAIL-}" ] || { echo "pack_sor2: budget check failed" >&2; exit 1; }
            echo "pack_sor2: budget check failed (PACK_ALLOW_FAIL=1: building on)" >&2
        fi
        rm -rf "$output_dir/pack-work"
        mkdir -p "$output_dir/audio/SOR2"
        cp "$output_dir/packs/SOR2/"*.PAK "$output_dir/audio/SOR2/"
        cp "$output_dir/packs/pak_check.inc" "$gen_dir/sat_pak_check.inc"
    else
        # JP/EU only: the launcher starts SoR2 as SOR2_JP unless told otherwise.
        SOR2_EDITION=${SOR2_EDITION:-3}
    fi
    # The JP/EU editions' packs (M2.3-region), when that cartridge is
    # present: the cartridge rebuilt in USA addresses (sor2_jp_image.py;
    # without the USA cartridge, from its tracked recipe), packed as the
    # USA one, SFX.PAK from its own boot as a Japanese console; on the
    # disc as /SOR2J.
    if [ -n "$jp_rom" ]; then
        "$repo_dir/invenv.sh" python -m tools.pack.sor2_jp_image "${us_rom:--}" "$jp_rom" "$jp_work/img.md" \
            --layout-out "$jp_work/layout.json" >&2
        if ! "$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$output_dir/packs-jp" --rom "$jp_work/img.md" \
                --no-jp --layout "$jp_work/layout.json" --work "$jp_work" --sfx-rom "$jp_rom" \
                --sfx-region ntsc-j ${PACK_ARGS-} >&2; then
            [ -n "${PACK_ALLOW_FAIL-}" ] || { echo "pack_sor2 (JP/EU): budget check failed" >&2; exit 1; }
            echo "pack_sor2 (JP/EU): budget check failed (PACK_ALLOW_FAIL=1: building on)" >&2
        fi
        mkdir -p "$output_dir/audio/SOR2J"
        cp "$output_dir/packs-jp/SOR2/"*.PAK "$output_dir/audio/SOR2J/"
        [ -f "$gen_dir/sat_pak_check.inc" ] || cp "$output_dir/packs-jp/pak_check.inc" "$gen_dir/sat_pak_check.inc"
    fi
    rm -rf "$jp_work"
    # The M2.1b gate's other half: an .ADP per SoR2 music request on the disc,
    # each passing the §4.1 layout checks (render_bgm_streams.py check).
    # SLICE_TRACKS narrows it for a test AUDIO_DIR.
    slice_tracks=
    [ -z "${SLICE_TRACKS-}" ] || slice_tracks="--track $SLICE_TRACKS"
    # shellcheck disable=SC2086
    if ! "$repo_dir/invenv.sh" python -m tools.pack.render_bgm_streams check "$output_dir/audio" $slice_tracks >&2; then
        [ -n "${PACK_ALLOW_FAIL-}" ] || { echo "render_bgm_streams: stream set incomplete (AUDIO_DIR)" >&2; exit 1; }
        echo "render_bgm_streams: stream set incomplete (PACK_ALLOW_FAIL=1: building on)" >&2
    fi
fi
if [ -n "${SOR1_PACKS-}" ]; then
    # pack_sor1 stops when a pack is over budget or a stream unpacks wrongly.
    (cd "$repo_dir" && ./invenv.sh python -m tools.pack.pack_sor1 "$output_dir/packs-sor1") >&2
    mkdir -p "$output_dir/audio/SOR1"
    cp "$output_dir/packs-sor1/SOR1/"*.PAK "$output_dir/audio/SOR1/"
    rm -rf "$output_dir/packs-sor1/work"
    [ "${PACK_GAME-}" != 1 ] || cp "$output_dir/packs-sor1/pak_check.inc" "$gen_dir/sat_pak_check.inc"
    (cd "$repo_dir" && ./invenv.sh python -m tools.pack.render_bgm_streams --game sor1 check "$output_dir/audio") >&2
fi
if [ -n "${SOR3_PACKS-}" ]; then
    (cd "$repo_dir" && ./invenv.sh python -m tools.pack.pack_sor3 "$output_dir/packs-sor3") >&2
    (cd "$repo_dir" && ./invenv.sh python -m tools.pack.verify_sor3_packs "$output_dir/packs-sor3") >&2
    (cd "$repo_dir" && ./invenv.sh python -m tools.pack.render_bgm_streams --game sor3 check "$output_dir/audio") >&2
    rm -rf "$output_dir/audio/SOR3" # not beside an older set from AUDIO_DIR
    cp -R "$output_dir/packs-sor3/SOR3" "$output_dir/audio/SOR3"
fi
if [ -n "${PAK_CHECK-}" ] && { [ ! -f "$gen_dir/sat_pak_check.inc" ] ||
    { [ "${PACK_GAME-}" = 1 ] && [ -z "${SOR1_PACKS-}" ]; }; }; then
    echo "PAK_CHECK=1 needs SOR2_PACKS=1 (or SOR1_PACKS=1 with PACK_GAME=1)" >&2
    exit 1
fi
if [ -n "${PAD_SCRIPT-}" ]; then
    "$repo_dir/invenv.sh" python -m tools.saturn.pad_script "$PAD_SCRIPT" "$gen_dir/sat_pad_script.inc"
    cp "$PAD_SCRIPT" "$output_dir/input.pad"
fi
if [ -n "${SOR2_ROUTE-}" ]; then
    "$repo_dir/invenv.sh" python -m tools.saturn.pad_script "$SOR2_ROUTE" "$gen_dir/sor2_route.inc" \
        --name k_sor2_route --compact ${SOR2_ROUTE_TICKS:+--ticks "$SOR2_ROUTE_TICKS"}
    cp "$SOR2_ROUTE" "$output_dir/route.txt"
fi
if [ -n "${SOR1_ROUTE-}" ]; then
    "$repo_dir/invenv.sh" python -m tools.saturn.pad_script "$SOR1_ROUTE" "$gen_dir/sor1_route.inc" \
        --name k_sor1_route --compact ${SOR1_ROUTE_TICKS:+--ticks "$SOR1_ROUTE_TICKS"}
    cp "$SOR1_ROUTE" "$output_dir/route.txt"
fi
sor1_flags=
[ -z "${SOR1_STOP_TICK-}" ] || sor1_flags="$sor1_flags -DSOR1_STOP_TICK=${SOR1_STOP_TICK}u"
[ -z "${SOR1_HOLD_LIFE-}" ] || sor1_flags="$sor1_flags -DSOR1_HOLD_LIFE"
[ -z "${SOR1_LOST_TICKS-}" ] || sor1_flags="$sor1_flags -DSOR1_LOST_TICKS=$(echo "$SOR1_LOST_TICKS" | tr ' ' ',')"
[ -z "${SOR1_SHOW_TICKS-}" ] || sor1_flags="$sor1_flags -DSOR1_SHOW_TICKS=$(echo "$SOR1_SHOW_TICKS" | tr ' ' ',')"
[ -z "${SOR1_SYNTH-}" ] || sor1_flags="$sor1_flags -DSOR1_SYNTH"
[ -z "${SOR1_LATE_TABLE-}" ] || sor1_flags="$sor1_flags -DSOR1_LATE_TABLE=${SOR1_LATE_TABLE}u"
[ -z "${SOR1_END_MARK-}" ] || sor1_flags="$sor1_flags -DSOR1_END_MARK=1u"
sor2_flags=
[ -z "${SOR2_STOP_TICK-}" ] || sor2_flags="$sor2_flags -DSOR2_STOP_TICK=${SOR2_STOP_TICK}u"
[ -z "${SOR2_P1-}" ] || sor2_flags="$sor2_flags -DSOR2_P1=$SOR2_P1"
[ -z "${SOR2_P2-}" ] || sor2_flags="$sor2_flags -DSOR2_P2=$SOR2_P2"
[ -z "${SOR2_HOLD_LIFE-}" ] || sor2_flags="$sor2_flags -DSOR2_HOLD_LIFE"
[ -z "${SOR2_SYNTH-}" ] || sor2_flags="$sor2_flags -DSOR2_SYNTH"
[ -z "${SOR2_SWITCH-}" ] || sor2_flags="$sor2_flags -DSOR2_SWITCH_FRAMES=$SOR2_SWITCH"
[ -z "${SOR2_LOG_BYTE-}" ] || sor2_flags="$sor2_flags -DSOR2_LOG_BYTE=${SOR2_LOG_BYTE}u"
[ -z "${SOR2_END_MARK-}" ] || sor2_flags="$sor2_flags -DSOR2_END_MARK=1u"
[ -z "${SOR2_SPRITE_MODE-}" ] || sor2_flags="$sor2_flags -DSOR2_SPRITE_MODE=$SOR2_SPRITE_MODE"
[ -z "${SOR2_CART_PACKS-}" ] || sor2_flags="$sor2_flags -DSOR2_CART_PACKS -DSOR2_MAX_PACKS=24u"

# Editions present in local/inputs/ for MANIFEST.BIN (graceful: none is fine).
"$repo_dir/invenv.sh" python -m tools.pack.rom_catalog "${SOR_INPUTS:-$repo_dir/local/inputs}" \
    --json "$gen_dir/rom-catalog.json" >&2

docker run --rm --platform=linux/amd64 --network=none \
    --user "$(id -u):$(id -g)" \
    --mount "type=bind,source=$repo_dir/src,target=/src,readonly" \
    --mount "type=bind,source=$source_dir,target=/disc,readonly" \
    --mount "type=bind,source=$repo_dir/tools/disc,target=/tools_disc,readonly" \
    --mount "type=bind,source=$repo_dir/saturn/diagnostic/xorriso-fixed-dates.sh,target=/xorriso-fixed-dates.sh,readonly" \
    --mount "type=bind,source=$output_dir,target=/work" \
    --env HOME=/tmp --env YAUL_CDB=0 \
    --env TZ=UTC --env SOURCE_DATE_EPOCH=1795392000 \
    --env MAKE_ISO_XORRISO=/xorriso-fixed-dates.sh \
    --env FAULT_LAUNCHER="${FAULT_LAUNCHER-}" --env FAULT_GAME="${FAULT_GAME-}" \
    --env BUP_SEED="${BUP_SEED-}" --env SOR2_EDITION="${SOR2_EDITION-}" --env SOR1_EDITION="${SOR1_EDITION-}" --env PAD_PROFILE="${PAD_PROFILE-}" --env PAD_SHELF="${PAD_SHELF-}" --env START_STAGE="${START_STAGE-}" --env VIDEO_HZ="${VIDEO_HZ-}" --env FOOTPRINT_OVERFLOW="${FOOTPRINT_OVERFLOW-}" \
    --env IMAGE_PAD="${IMAGE_PAD-}" --env IMAGE_PAD_GAME="${IMAGE_PAD_GAME:-sor3}" \
    --env LINK_LAYOUT="${LINK_LAYOUT:-sor}" --env EXTRA_CFLAGS_ALL="${EXTRA_CFLAGS_ALL-}" \
    --env AUDIO_TRACK="${AUDIO_TRACK:-S2_00.ADP}" --env AUDIO_BENCH="${AUDIO_BENCH-}" \
    --env AUDIO_FAULT_HEAD="${AUDIO_FAULT_HEAD-}" --env PAK_CHECK="${PAK_CHECK-}" --env PACK_GAME="${PACK_GAME:-2}" \
    --env SOR2_SLICE="${SOR2_SLICE-}" --env SOR2_FLAGS="$sor2_flags" \
    --env SOR1_SLICE="$SOR1_SLICE" --env SOR1_FLAGS="$sor1_flags" \
    "$sdk_image" /bin/sh -ec '
        mkdir -p /work/src && cd /work/src
        cp /src/common/*.c /src/common/*.h /src/common/*.inc /disc/Makefile /disc/footprint.x /disc/sor.x .
        cp /src/audio/ym_scsp.c /src/audio/ym_scsp.h /src/audio/scsp_seq68k.inc .
        cp /src/sor2/game/*.c /src/sor2/game/*.h /src/sor2/render/*.c /src/sor2/render/*.h \
            /src/sor2/saturn/*.c /src/sor2/saturn/*.h /src/sor2/sound/*.c /src/sor2/sound/*.h .
        cp /src/sor1/game/*.c /src/sor1/game/*.h /src/sor1/saturn/*.c /src/sor1/saturn/*.h \
            /src/sor1/sound/*.c /src/sor1/sound/*.h .
        # src/sor2/render includes "../game/sor2_game.h" (the repository layout).
        mkdir -p /work/game && cp /src/sor2/game/*.h /work/game/
        printf "#define SAT_AUDIO_TRACK \"AUDIO/%s\"\n" "$AUDIO_TRACK" > sat_audio_track.h
        # The pinned specs with the link script swapped (sor.x header).
        sed "s|-T ldscripts/yaul.x|-T /work/src/sor.x|" \
            "$(find "$YAUL_INSTALL_ROOT" -name yaul.specs | head -n 1)" > sor.specs
        grep -q "sor.x" sor.specs
        cp /src/common/exec_switch.S exec_switch.sx
        cp /src/common/sor_fiber.S sor_fiber_sh2.sx
        rm -f sor_fiber_host.c
        cp /src/launcher/main.c launcher_main.c
        cp /src/launcher/shelf_model.* /src/launcher/ui_shelf.* /src/launcher/jukebox_model.* \
            /src/launcher/ui_jukebox.* .
        cp /src/stub_game/main.c stub_game_main.c
        common_flags=${EXTRA_CFLAGS_ALL-}
        if [ -f /work/gen/sat_pad_script.inc ]; then
            cp /work/gen/sat_pad_script.inc .
            common_flags="$common_flags -DSAT_PAD_SCRIPT"
        fi
        for target in sor1 sor2 sor3 launcher; do
            flags=$common_flags
            case $target in
                launcher)
                    [ -z "$FAULT_LAUNCHER" ] || flags="$flags -DSAT_EXEC_FAULT_CRC=$FAULT_LAUNCHER"
                    [ -z "$BUP_SEED" ] || flags="$flags -DSAT_BUP_SEED=$BUP_SEED"
                    [ -z "$SOR2_EDITION" ] || flags="$flags -DLAUNCHER_SOR2_EDITION=$SOR2_EDITION"
                    [ -z "$SOR1_EDITION" ] || flags="$flags -DLAUNCHER_SOR1_EDITION=$SOR1_EDITION"
                    [ -z "$PAD_PROFILE" ] || flags="$flags -DLAUNCHER_SCRIPT_PROFILE=$PAD_PROFILE"
                    [ -z "$START_STAGE" ] || flags="$flags -DLAUNCHER_START_STAGE=$START_STAGE"
                    [ ! -f sat_pad_script.inc ] || [ -n "$PAD_SHELF" ] || flags="$flags -DLAUNCHER_GATE"
                    [ -z "$VIDEO_HZ" ] || flags="$flags -DLAUNCHER_VIDEO_HZ=$VIDEO_HZ"
                    launcher_flags=$flags
                    program=LAUNCHER ;;
                *)
                    [ -z "$FAULT_GAME" ] || flags="$flags -DSAT_EXEC_FAULT_CRC=$FAULT_GAME"
                    [ -z "$AUDIO_BENCH" ] || flags="$flags -DSAT_AUDIO_BENCH=$AUDIO_BENCH"
                    [ -z "$AUDIO_FAULT_HEAD" ] || flags="$flags -DSAT_AUDIO_FAULT_HEAD_OVERRUN"
                    flags="$flags -DSAT_PACK_GAME=$PACK_GAME"
                    if [ "$target" = "sor$PACK_GAME" ] && [ -n "$PAK_CHECK" ]; then
                        cp /work/gen/sat_pak_check.inc .
                        flags="$flags -DSAT_PAK_CHECK"
                    fi
                    if [ "$target" = sor2 ] && [ -n "$FOOTPRINT_OVERFLOW" ]; then
                        flags="$flags -DSOR_FOOTPRINT_OVERFLOW_TEST=$FOOTPRINT_OVERFLOW"
                    fi
                    if [ "$target" = "$IMAGE_PAD_GAME" ] && [ -n "$IMAGE_PAD" ]; then
                        flags="$flags -DSOR_IMAGE_PAD=$IMAGE_PAD"
                    fi
                    if [ "$target" = sor2 ] && [ -n "$SOR2_SLICE" ]; then
                        flags="$flags $SOR2_FLAGS"
                        if [ -f /work/gen/sor2_route.inc ]; then
                            cp /work/gen/sor2_route.inc .
                            flags="$flags -DSOR2_ROUTE"
                        fi
                    fi
                    if [ "$target" = sor1 ] && [ "$SOR1_SLICE" = 1 ]; then
                        flags="$flags $SOR1_FLAGS"
                        if [ -f /work/gen/sor1_route.inc ]; then
                            cp /work/gen/sor1_route.inc .
                            flags="$flags -DSOR1_ROUTE"
                        fi
                    fi
                    program=$(echo "$target" | tr a-z A-Z) ;;
            esac
            make --no-print-directory NOCOLOR=1 TARGET=$target SH_BUILD_DIR=/work/obj/$target \
                LINK_LAYOUT=$LINK_LAYOUT EXTRA_CFLAGS="$flags" SOR2_SLICE="${SOR2_SLICE:-0}" SOR1_SLICE="$SOR1_SLICE" \
                /work/obj/$target/$program.bin
            size=$(wc -c < /work/obj/$target/$program.bin)
            max=409600
            [ "$target" != sor3 ] || max=847872
            if [ "$size" -gt "$max" ]; then
                echo "footprint: $program.bin is $size bytes, over $max (master plan 3.2)" >&2
                exit 1
            fi
        done
        mkdir -p /work/cd
        cp -R /work/audio/. /work/cd/
        for program in SOR1 SOR2 SOR3 LAUNCHER; do
            cp /work/obj/$(echo $program | tr A-Z a-z)/$program.bin /work/cd/$program.BIN
        done
        python3 -I /tools_disc/manifest.py /work/cd/MANIFEST.BIN \
            /work/cd/LAUNCHER.BIN /work/cd/SOR1.BIN /work/cd/SOR2.BIN /work/cd/SOR3.BIN \
            --root /work/cd --catalog /work/gen/rom-catalog.json
        make --no-print-directory NOCOLOR=1 TARGET=launcher SH_BUILD_DIR=/work/obj/launcher \
            LINK_LAYOUT=$LINK_LAYOUT EXTRA_CFLAGS="$launcher_flags" IMAGE_DIRECTORY=/work/cd IMAGE_1ST_READ_BIN=1ST_READ.BIN \
            SH_PROGRAM=LAUNCHER build >/dev/null
        mv LAUNCHER.iso /work/'"$program"'.iso
        mv LAUNCHER.cue /work/'"$program"'.cue
        sed -i "s/LAUNCHER.iso/'"$program"'.iso/" /work/'"$program"'.cue
        cd /work
        for program in LAUNCHER SOR1 SOR2 SOR3; do
            obj=obj/$(echo $program | tr A-Z a-z)
            end=$(grep -E " [A-Za-z] __end$" $obj/$program.sym | cut -d" " -f1)
            printf "%s __end=0x%s bin=%s\n" "$program" "$end" "$(wc -c < cd/$program.BIN)"
            cp $obj/$program.map $obj/$program.sym .
            # No 68000 code may be linked (master plan 1.2 rule 1).
            if grep -E " _?(m68k_|md_vdp|md_bus|md_render|mdrt_|aot_)" $obj/$program.sym >&2 ||
                grep -E "(m68k|md_vdp|md_bus|aot_recomp|_aot)[a-z_]*\.o" $obj/$program.map >&2; then
                echo "$program: 68000 runtime linked" >&2
                exit 1
            fi
        done > footprint.txt
    '

cd "$output_dir"
cat footprint.txt >&2
shasum -a 256 "$program.cue" "$program.iso" cd/*.BIN > SHA256SUMS
cd "$repo_dir" && ./invenv.sh python -m tools.disc.iso_to_bin "$output_dir/$program.iso" "$output_dir/satiator" >&2
printf '%s\n' "$output_dir"
