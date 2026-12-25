#!/bin/sh
# SoR1's pictures in the emulator against md_render, in Smooth and in Original (M3.3-video).
#
# Usage: AUDIO_DIR=DIR tools/saturn/sor1_picture_check.sh OUT_DIR [ROUTE...]
#   ROUTE    a name in the table below, by default all: together they show the title, the
#            menus, each stage, each boss, the police car, both endings and the attract
#            screens with planes 128 cells wide
#   TICKS    other ticks (multiples of 50, rising), for one ROUTE
#   ROM      default local/inputs/streets-of-rage-world.gen
#   CORE     default AUDIO_DIR/SOR1/CORE.PAK
#   SS_CART  default none
#
# For each route one SOR1.BIN with the route compiled in, which holds the listed ticks and
# shows each in Smooth and Original in turn (SOR1_SHOW_TICKS, sor1_sat_main.c). At each hold
# Mednafen is stopped, a copy of its state is resumed and recorded for 80 frames, and then the
# run goes on from the state. Every one of those frames must be one of the two host
# pictures, and both must be seen. The host's come from sor1_native_run.c --picture-files,
# which holds that VDP state equal to the reference's. OUT_DIR/ROUTE.txt has a line for each
# tick; the last line printed is "picture check: PASS" or "picture check: FAIL".
set -eu
[ "$#" -ge 1 ] || { echo "Usage: AUDIO_DIR=DIR $0 OUT_DIR [ROUTE...]" >&2; exit 2; }
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
shift
cd "$repo_dir"
# shellcheck source=tools/decomp/sor1_routes.sh
. tools/decomp/sor1_routes.sh
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-world.gen"}
core=${CORE:-"$AUDIO_DIR/SOR1/CORE.PAK"}

ticks_of() {
    case $1 in
    # title, player and menu screens, story; stages 1 to 8, each with its boss, its bonus screen
    # or police car (Original drops sprites at 7500, 16250, 29250, 60750, 83000 and 126500);
    # the last talk (a tall panel), the good ending and the credits
    1p-axel) echo 500 750 1000 1500 1750 2100 5000 7500 11500 12000 12250 12500 16250 24000 29250 37500 \
        45000 52000 60750 75000 83000 110000 124500 126500 140000 159000 163000 165500 166500 169000 \
        170500 172000 173750 ;;
    # two players: the police car, bosses, more dropped sprites, the bad ending
    2p-bad-ending) echo 1000 2250 2750 10250 12500 22750 26000 42000 46000 56500 72250 82000 88250 108500 \
        138000 159000 177000 183000 185000 187000 190000 195000 ;;
    attract) echo 3300 3500 11550 11850 ;;
    *) echo "no ticks listed for $1: set TICKS" >&2; exit 2 ;;
    esac
}

native=$out/sor1_native_run
m=tools/host_ref/mdrt
clang -std=c11 -O2 -Wno-unknown-attributes -DMDRT_TRACE_HOOK -DMDRT_WHOLE_RUN -DSOR_GAME_ID=1 -DSOR1_RENDER -I$m -Isrc/common -Isrc/sor1/game \
    -Isrc/sor2/render -Itests/parity/host_yaul tests/parity/sor1_native_run.c $m/m68k.c $m/md_bus.c $m/md_vdp.c \
    $m/md_render.c $m/md_dac.c src/sor1/game/*.c src/sor2/render/sor2_vdp_port.c src/common/sat_spak.c \
    src/common/sat_crc32.c src/common/sor_game_mem.c src/common/sor_fiber.c src/common/sor_fiber_host.c -o "$native"

emulate() { # HOME [options]: starts Mednafen, muted; its process is $pid
    e_home=$1
    shift
    rm -f "${e_home:?}/mednafen.lck"
    MEDNAFEN_HOME="$e_home" /opt/homebrew/bin/mednafen -ss.cart "${SS_CART:-none}" -autosave 1 \
        -filesys.fname_sav %f.%x -force_module ss -sound 0 -nothrottle 1 -ss.region_autodetect 0 -ss.region_default na \
        -video.glvsync 0 -video.blit_timesync 0 "$@" "$cue" >> "$e_home/mednafen.log" 2>&1 &
    pid=$!
}

all=PASS
[ "$#" -gt 0 ] || set -- 1p-axel 2p-bad-ending attract
for route in "$@"; do
    ticks=${TICKS:-$(ticks_of "$route")}
    last=${ticks##* }
    script=research/m3.1b-routes/$route.txt
    hold=$(sor1_hold "$route")
    console=$(sor1_console "$route")
    work=$out/$route
    rm -rf "${work:?}"
    mkdir -p "$work/host" "$work/run/sav"
    # shellcheck disable=SC2086
    "$native" "$rom" "$core" "$script" "$console" "$work/host-run" $hold --pictures 50 --picture-files "$work/host" \
        > "$work/host.txt" 2>&1 || { tail -n 3 "$work/host.txt"; exit 1; }
    rm -rf "${work:?}/host-run"
    for t in $ticks; do mv "$work/host/smooth-$t.ppm" "$work/host/original-$t.ppm" "$work/"; done
    rm -rf "${work:?}/host"
    build=$(SOR1_SLICE=1 SOR2_SLICE=0 PAD_SCRIPT=saturn/disc/gates/m33_launch.pad SOR1_ROUTE="$repo_dir/$script" \
        SOR1_ROUTE_TICKS=$((last + 20)) SOR1_STOP_TICK=$((last + 10)) SOR1_HOLD_LIFE=${hold:+1} SOR1_END_MARK=1 \
        SOR1_SHOW_TICKS="$ticks" SOR1_LOST_TICKS="$(sor1_lost "$route")" \
        sh saturn/disc/build_collection.sh slice 2> "$work/build.log" | tail -n 1)
    cue=$(ls "$build"/satiator/*.cue)
    cp local/mednafen/saturn-quiet/mednafen.cfg "$work/run/"
    ln -s "$repo_dir/local/mednafen/saturn-quiet/firmware" "$work/run/firmware"
    : > "$out/$route.txt"
    before=0
    for t in $ticks; do
        emulate "$work/run"
        # The mark "SOR2END", H and the tick is in the Backup RAM file about 3 emulated seconds after the
        # hold starts (sor2_slice_run.sh); the hold is 20 seconds, 2 to 4 of the clock.
        want=$(printf 'SOR2ENDH%08x' "$t")
        limit=$(($(date +%s) + 60 + (t - before) / 60))
        found=
        while [ -z "$found" ] && [ "$(date +%s)" -lt "$limit" ] && kill -0 "$pid" 2> /dev/null; do
            sleep 0.2
            for bkr in "$work"/run/sav/*.bkr; do
                [ -f "$bkr" ] || continue
                got=$(tail -c 16 "$bkr" | head -c 8 | tr -d '\0')$(tail -c 8 "$bkr" | head -c 4 | od -An -tx1 | tr -d ' ')
                [ "$got" != "$want" ] || found=1
            done
        done
        kill -INT "$pid" 2> /dev/null || true
        wait "$pid" || true
        before=$t
        if [ -z "$found" ]; then
            echo "$route $t: the run did not hold here ($route.log): FAIL" >> "$out/$route.txt"
            cp "$work/run/mednafen.log" "$out/$route.log"
            break
        fi
        for seconds in 1 2 4 8; do # a busy machine records fewer frames in a second
            rm -rf "${work:?}/rec"
            cp -R "$work/run" "$work/rec"
            emulate "$work/rec" -qtrecord "$work/rec/capture.mov"
            sleep "$seconds"
            kill -INT "$pid"
            wait "$pid" || true
            mkdir "$work/rec/f"
            # as sor2_slice_picture.sh; 80 frames have both modes
            ffmpeg -nostdin -loglevel error -y -i "$work/rec/capture.mov" -frames:v 80 \
                -vf "scale=330:240:flags=neighbor,crop=320:240:5:0" -pix_fmt rgb24 "$work/rec/f/%03d.ppm"
            [ ! -f "$work/rec/f/080.ppm" ] || break
        done
        ./invenv.sh python -m tools.saturn.sor1_picture_check "$work" "$t" | sed "s/^/$route /" >> "$out/$route.txt"
        rm -rf "${work:?}/rec"
    done
    cat "$out/$route.txt"
    if grep -q 'FAIL$' "$out/$route.txt" || [ "$(grep -c 'PASS$' "$out/$route.txt")" -ne "$(echo "$ticks" | wc -w)" ]; then
        all=FAIL
    fi
    rm -rf "${work:?}/run" "${build:?}"
    rm -f "${work:?}"/smooth-*.ppm "${work:?}"/original-*.ppm
done
rm -f "${native:?}"
echo "picture check: $all"
[ "$all" = PASS ]
