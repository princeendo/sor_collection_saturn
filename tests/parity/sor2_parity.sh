#!/bin/sh
# Host parity of the lifted SoR2 routines in src/sor2/game/ (M2.2b; master
# plan §5.2 item 4). Needs the cartridge.
#
# For every routine tagged "@routine $XXXXXX" in src/sor2/game/:
#   1. capture calls on the lag-free reference: 512 spread over Stage 1 of the
#      two-player route (research/m2.2a-routes/2p-ab-brawl.txt, from tick
#      1623) and 128 on the mid-game join script
#      (tests/parity/scripts/sor2_p2_join.txt, from tick 2100);
#   2. replay each capture on the 68000 interpreter and the lifted C
#      (tests/parity/sor2_parity.c, clang -fsanitize=address,undefined, and
#      SOR2_CHECK_ALIGN: an odd word address stops the run), with
#      cartridge data from a freshly built CORE_US.PAK;
#   3. replay again with the routine's sweeps (below), which move the
#      captured state across paths the route seldom takes.
# Failure case: each routine's mutants (a copy of its source with one
# deliberate error) must fail the same replays.
#
# Usage: tests/parity/sor2_parity.sh OUT_DIR
#   ROM      default local/inputs/streets-of-rage-2-usa.md
#   ENTRIES  only these entries (space-separated, e.g. "0053EA 004B18");
#            default every tagged routine. The gate runs them all.
# Writes OUT_DIR/parity.txt; its last line is "parity: PASS" or
# "parity: FAIL". Exit 0 only on PASS.
set -eu

if [ "$#" -ne 1 ]; then
    printf 'Usage: %s OUT_DIR\n' "$0" >&2
    exit 2
fi
repo_dir=$(CDPATH='' cd -- "$(dirname -- "$0")/../.." && pwd)
mkdir -p "$1"
out=$(CDPATH='' cd -- "$1" && pwd)
rom=${ROM:-"$repo_dir/local/inputs/streets-of-rage-2-usa.md"}
cd "$repo_dir"
m=tools/host_ref/mdrt
game=src/sor2/game
report="$out/parity.txt"
: > "$report"

"$repo_dir/invenv.sh" python -m tools.pack.pack_sor2 "$out/packs" --rom "$rom" --no-jp \
    --work "$out/pack-work" > "$out/pack.out"
core="$out/packs/SOR2/CORE_US.PAK"
clang -std=c11 -Wall -Wextra -Werror -O2 -I$m -DMDRT_TRACE_HOOK $m/replay_capture.c $m/m68k.c \
    $m/md_bus.c $m/md_vdp.c $m/md_render.c $m/md_dac.c -o "$out/capture"

runner() { # OUT REPLACED_SOURCE REPLACEMENT [extra clang flags]
    r_out=$1
    r_old=$2
    r_src=$3
    shift 3
    # shellcheck disable=SC2046
    clang -std=c11 -Wall -Wextra -Werror -I$m -Isrc/common -I$game -DREPLAY_NO_MAIN -DREPLAY_NO_AOT -DSOR2_CHECK_ALIGN \
        "$@" tests/parity/sor2_parity.c $(ls $game/*.c | grep -v "^$r_old\$") $([ "$r_src" = none ] || echo "$r_src") \
        src/common/sat_spak.c src/common/sat_crc32.c src/common/sor_game_mem.c \
        $m/replay_run.c $m/m68k.c -o "$r_out"
}
runner "$out/sor2_parity" none none -O1 -g -fsanitize=address,undefined \
    -fno-sanitize-recover=undefined

capture() { # ENTRY FIRST_TICK EVERY MAX SCRIPT FILE [run_mdrt options]
    entry=$1 first=$2 every=$3 max=$4 script=$5 file=$6
    shift 6
    rm -rf "$out/capture-run"
    REPLAY_FIRST_FRAME=$first "$out/capture" --capture "$entry:$every:$max:r" "$file" \
        --no-ppm "$@" --lag-free --timing exact --script "$script" ntsc-u "$rom" \
        "$out/capture-run" > "$file.out"
    rm -rf "$out/capture-run"
    tail -n 1 "$file.out"
}

# Capture spacing per routine (calls on the route's Stage 1 / 512, about).
every() {
    case $1 in
    021F6A) echo 27 ;;
    021DD8) echo 27 ;;
    00EDDC) echo 160 ;;
    0053EA) echo 240 ;;
    004B18) echo 60 ;;
    0052B4) echo 27 ;;
    00E508) echo 27 ;;
    007B20) echo 27 ;;
    00EFA0) echo 60 ;;
    00F234) echo 60 ;;
    00F342) echo 60 ;;
    01101A) echo 216 ;;
    020BDC) echo 27 ;;
    *) echo 750 ;;
    esac
}
# Sweeps per routine: "OFFSET FROM TO [--step N] [--poke OFFSET DELTA]" on
# object words (A5, or A2 for $010F0C, $00EDDC, $0053EA and $004B18), or on work RAM when the
# offset is an address $FFxxxx (tests/parity/sor2_parity.c); a sweep runs
# on the first 128 captures unless it gives its own --max.
sweeps() {
    case $1 in
    020D0E) printf '%s\n' "2 -160 160" "6 -160 160" "E 0 1" "1E 0 65280 --step 256" ;;
    020DF4) printf '%s\n' "16 -2 2" "18 -2 2" "1E 0 65280 --step 256" "16 -2 2 --poke 48 2 --max 640" ;;
    021E98) printf '%s\n' "6C 0 5376 --step 256 --set8 6C 0 --or8 49 8 --max 640" \
        "2 -160 160 --or8 49 8 --set8 6C 4" "6 -160 160 --or8 49 8 --set8 6C 4" \
        "20 -160 160 --or8 49 8 --set8 6C 10" "24 -160 160 --or8 49 8 --set8 6C 10" \
        "E 0 1 --or8 49 8 --set8 6C 4" "6D 0 65280 --step 256 --or8 49 8 --set8 6C 4" ;;
    021DD8) printf '%s\n' "2 -160 160 --poke 5E 1" "24 -160 160 --poke 5E 1" "1E 0 65280 --step 256 --poke 5E 1" \
        "A 0 65280 --step 256 --poke 5E 1" ;;
    0053EA) printf '%s\n' "24 -96 96" "6A -32 32" "24 -96 96 --poke 6A 16" ;;
    004B18)
        # Self's X, half width and depth; then the first two of the six
        # objects at $FFF700 forced touchable (+$32 bit 6, +$49 bit 7); the
        # half width over its whole range, where d - limit overflows (the
        # original tests N alone); self marked touching nothing (+$48); and
        # only the sixth object ($FFF980) forced, with self widened (+$66 and
        # +$6A up 200) and its X over the whole word, so the loop's last pass
        # is reached.
        on="--or8 FFF732 40 --or8 FFF749 80 --or8 FFF7B2 40 --or8 FFF7C9 80"
        printf '%s\n' "2 -96 96" "66 -24 24" "24 -64 64" "2 -160 160 --step 2 $on" "24 -96 96 --step 2 $on" \
            "66 0 65280 --step 256 $on" "2 -160 160 --step 8 --or8 48 80 $on" \
            "2 -32768 32752 --step 16 --poke 66 200 --poke 6A 200 --or8 FFF9B2 40 --or8 FFF9C9 80 --max 32" ;;
    0052B4)
        # Self's X and depth; then the object at $FFF100 made grabbable
        # (+$49 = $80, +$50 and +$5E zero) with self's half-depth up 200
        # and its X over the whole word, facing either way; and the same
        # object already held (+$49 bit 4) or off the ground (+$5E 1).
        g="--set8 FFF149 80 --set8 FFF150 00 --set8 FFF151 00 --set8 FFF15E 00 --set8 FFF15F 00 --poke 6A 200"
        printf '%s\n' "2 -96 96" "24 -64 64" "2 -32768 32752 --step 16 $g --max 64" \
            "2 -32768 32752 --step 16 $g --or8 0F 01 --max 64" "2 -32768 32752 --step 64 $g --or8 FFF149 10 --max 32" \
            "2 -32768 32752 --step 64 $g --set8 FFF15F 01 --max 32" ;;
    00EFA0)
        # Every direction (+$D2), speeds, both facings, and a walk into the
        # area's limits (shadow X and Y moved).
        printf '%s\n' "D2 -8 8" "D6 -64 64 --step 4" "D2 -8 8 --or8 0F 01" "20 -4096 4096 --step 64" \
            "24 -512 512 --step 8" "20 -4096 4096 --step 64 --or8 0F 01 --set8 D2 00 --set8 D3 06" ;;
    00E508)
        # Objects $FFF100 and $FFF600 put in use, then $FFF100 out of use,
        # then $FFF300's state word moved across zero.
        printf '%s\n' "FFF100 0 0 --set8 FFF101 01 --set8 FFF601 01" "FFF100 0 0 --set8 FFF100 00 --set8 FFF101 00" \
            "FFF300 -2 2" ;;
    007B20)
        # The timer over every value (high byte of the word at $FFFC4C),
        # with the small object $FFFA60 of type $6C, its last frame shown
        # or not.
        t="--set8 FFFA6C 00 --set8 FFFA6D 6C"
        printf '%s\n' "FFFC4C 0 16128 --step 256" "FFFC4C 0 16128 --step 256 $t" \
            "FFFC4C 0 16128 --step 256 $t --or8 FFFA7E 01" "FFFC4C 0 0 $t --set8 FFFC4C 00 --or8 FFFA7E 01" \
            "FFFC4C 0 0 $t --set8 FFFC4C 00 --set8 FFFA7E 00" ;;
    00F234 | 00F342)
        # Choose again (+$DC = 0, so the count goes negative) with player 2
        # in play (state 2, +$49 bit 7) at offsets across player 1's
        # distance, and with player 1 or both out of play; keep a target
        # in each state 0-$34 (player 1's state word swept); and self's X
        # and Y over a range.
        p2="--set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80"
        printf '%s\n' "20 -160 160 --step 2 --set8 DC 00 --set8 DD 00 $p2" "24 -96 96 --step 2 --set8 DC 00 --set8 DD 00 $p2" \
            "FFF020 -256 256 --step 4 --set8 DC 00 --set8 DD 00 $p2" \
            "FFF024 -128 128 --step 2 --set8 DC 00 --set8 DD 00 $p2 --set8 FFF049 00" \
            "20 0 0 --set8 DC 00 --set8 DD 00 $p2 --set8 FFEF00 00 --set8 FFEF01 00" \
            "20 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00" \
            "FFEF00 0 52 --set8 DC 00 --set8 DD 05 --set8 D8 FF --set8 D9 FF --set8 DA EF --set8 DB 00 --set8 FFEF00 00 --set8 FFEF01 00" \
            "20 -160 160 --step 4" "24 -96 96 --step 4" ;;
    01101A)
        # A linked object (+$32 bit 0, +$34 = $FFF700): as captured, with
        # frames on either side, facing left, and other animations.
        link="--or8 32 01 --set8 34 FF --set8 35 FF --set8 36 F7 --set8 37 00"
        printf '%s\n' "18 0 0 $link" "18 -3 3 $link" "18 -3 3 --or8 0F 01 $link" "0E 0 8 --step 2 $link" ;;
    020BDC)
        # Work RAM bytes: both marker orders ($FFFC11 bit 0), nothing to
        # draw ($FFFC17), a large object naming two small objects in turn
        # (+$1F) or a negative one, and a linked object. (A mutant that
        # follows a negative +$1F is equivalent here: it names $FF0AA0 and
        # up, outside the object tables, where drawing changes nothing.)
        printf '%s\n' "FFFC10 0 0 --set8 FFFC11 01" "FFFC10 0 0 --set8 FFFC11 00" "FFFC10 0 0 --set8 FFFC17 00" \
            "FFFC10 0 0 --set8 FFEF1F 03 --set8 FFFA7F 04" "FFFC10 0 0 --set8 FFEF1F 85" \
            "FFFC10 0 0 --or8 FFEF32 01 --set8 FFEF34 FF --set8 FFEF35 FF --set8 FFEF36 F7 --set8 FFEF37 00" ;;
    00EDDC)
        # X and Y velocity and position across the limits; then the area
        # rows with edges (stage word $FFFC42, section $FFFC44; the list is
        # at $00D890 + word + the offset stored there): word 0 sections 2
        # (a right edge) and 12 (left and right), word 8 section 6 (a left
        # wall), word 4 section 8 (a left edge); then a held object (bit 5 of +$49, +$86 = player
        # 2's object) clamped at both ends.
        printf '%s\n' "40 -2048 2048 --step 16" "44 -512 512 --step 4" "20 -4096 4096 --step 32" \
            "24 -512 512 --step 4 --poke 44 -1"
        for row in "00 02" "00 0C" "08 06" "04 08"; do
            set -- $row
            printf '%s\n' "40 -2048 2048 --step 8 --set8 FFFC43 $1 --set8 FFFC45 $2 --set8 FFFC42 0 --set8 FFFC44 0" \
                "44 -512 512 --step 4 --poke 44 -1 --set8 FFFC43 $1 --set8 FFFC45 $2 --set8 FFFC42 0 --set8 FFFC44 0" \
                "24 -256 256 --step 2 --poke 40 -256 --set8 FFFC43 $1 --set8 FFFC45 $2 --set8 FFFC42 0 --set8 FFFC44 0" \
                "24 -256 256 --step 2 --poke 40 256 --set8 FFFC43 $1 --set8 FFFC45 $2 --set8 FFFC42 0 --set8 FFFC44 0"
        done
        printf '%s\n' "40 -8192 8192 --step 64 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F0 --set8 89 00"
        ;;
    esac
}
# Mutants per routine: sed expressions on its source file.
mutants() {
    case $1 in
    020D0E) printf '%s\n' 's/0x80u + sor2_r16(obj + OBJ_Y)/0x81u + sor2_r16(obj + OBJ_Y)/' \
        's/y >= 0x170u/y >= 0x16Fu/' 's/x >= 0x1C0u/x > 0x1C0u/' 's/x < 0x60u/x <= 0x60u/' \
        's/y < 0x60u/y <= 0x60u/' ;;
    021E98) printf '%s\n' 's/if (frame >= 0x0Cu)/if (frame > 0x0Cu)/' 's/x = (uint16_t)(x - half);/x = (uint16_t)(x - half + 1u);/' \
        's/if ((life \& 0x80u) != 0u)/if (life == 0u)/' ;;
    021DD8) printf '%s\n' 's/y >= 0x1C0u || count/y >= 0x170u || count/' 's/0x7Au + sor2_r16/0x7Bu + sor2_r16/' ;;
    010F0C) printf '%s\n' "s/0x24u, 0x44u, 0x5Eu, 0x06u/0x24u, 0x44u, 0x5Au, 0x06u/" \
        "s/sor2_w32(obj + push_at, 0u);/sor2_w32(obj + push_at, 1u);/" ;;
    021F6A) printf '%s\n' 's/draw_depth(order\[i\]) >= draw_depth/draw_depth(order[i]) > draw_depth/' \
        's/if (!draw_in_use(order\[j\]))/if (0)/' ;;
    020DF4) printf '%s\n' 's/< 0xFA00u/< 0xF900u/' 's/(uint16_t)(position + 6u)/(uint16_t)(position + 4u)/' \
        's/if (timer != 1u)/if (timer != 2u)/' ;;
    0053EA) printf '%s\n' 's/(int16_t)d <= (int16_t)limit/(int16_t)d < (int16_t)limit/' 's/if ((d \& 0x8000u) != 0u)/if (0)/' \
        's/(uint16_t)(a_half \* 2u)/a_half/' 's/sor2_r16(b + OBJ_DEPTH) - b_half/sor2_r16(b + OBJ_DEPTH) + b_half/' ;;
    004B18) printf '%s\n' 's/\& 0x40u) == 0u/\& 0x20u) == 0u/' 's/TOUCH_COUNT = 6u/TOUCH_COUNT = 5u/' \
        's/+ o_half + o_half)/+ o_half)/' 's/if ((d \& 0x8000u) != 0u) {/if (0) {/' \
        's/(sor2_r16(self + OBJ_X) - s_half)/(sor2_r16(self + OBJ_X) - s_half + 1u)/' \
        's/if (((uint16_t)(d - limit) \& 0x8000u) != 0u) {/if ((int16_t)d < (int16_t)limit) {/' \
        's/|| (sor2_r8(self + OBJ_FLAGS_48) \& 0x80u) != 0u//' ;;
    0052B4) printf '%s\n' 's/(flags \& 0x30u) != 0u/(flags \& 0x20u) != 0u/' \
        's/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) == 0u) o49 |= 0x01u;//' 's/sor2_w32(self + OBJ_HELD_BY, 0u);//' \
        's/if (other == self ||/if (/' 's/(uint16_t)(half + half)/half/' 's/GRAB_COUNT = 8u/GRAB_COUNT = 7u/' \
        's/|| sor2_r16(other + OBJ_HEIGHT) != 0u//' ;;
    00EFA0) printf '%s\n' 's/? (dx \& 0x80000000u) == 0u :/? (dx \& 0x80000000u) != 0u :/' 's/<< 16) >> 4)/<< 16) >> 3)/' \
        's/sor2_w16(self + OBJ_WALKED, 0u);/sor2_w16(self + OBJ_WALKED, 1u);/' 's/r.clamped != 0u ||/0 ||/' \
        's/signs\[0\], step)/signs[1], step)/' 's/(sor2_r16(self + OBJ_DIR) \& 7u)/(sor2_r16(self + OBJ_DIR) \& 3u)/' ;;
    00E508) printf '%s\n' 's/!= 0u) count++;/== 0u) count++;/' 's/ENEMY_COUNT = 6u/ENEMY_COUNT = 5u/' ;;
    007B20) printf '%s\n' 's/(timer \& 0x3Eu)/(timer \& 0x3Fu)/' 's/(uint8_t)(timer - 1u)/(uint8_t)(timer - 2u)/' \
        's/sor2_w16(TIMER_VALUE, 0u);/sor2_w16(TIMER_VALUE, 1u);/' 's/if (!running \&\& (sor2_r8/if (running \&\& (sor2_r8/' \
        's/(running ? 2u : 0u)/(running ? 3u : 0u)/' ;;
    00F234 | 00F342)
        if [ "$1" = 00F342 ]; then
            printf '%s\n' 's/state == 0x0Au || state == 0x06u/state == 0x0Au || state == 0x07u/' \
                's/\& 0x80u) != 0u) \&\& in_play(PLAYER2)/\& 0x40u) != 0u) \&\& in_play(PLAYER2)/'
        fi
        printf '%s\n' 's/if (sum1 <= sum2) {/if (sum1 < sum2) {/' 's/dirs = (uint8_t)(dirs >> 2);/dirs = (uint8_t)(dirs >> 1);/' \
        's/sor2_w16(self + OBJ_RECHECK, RECHECK);/sor2_w16(self + OBJ_RECHECK, 0x1Fu);/' \
        's/sor2_w16(self + OBJ_RECHECK, 0u);/sor2_w16(self + OBJ_RECHECK, 1u);/' \
        's/return state != 0u \&\& state < IN_PLAY_LIMIT;/return state < IN_PLAY_LIMIT;/' 's/0x02u);$/0x01u);/' ;;
    01101A) printf '%s\n' 's/x = 0u - x;/x = 1u - x;/' 's/- 0x10000u);/- 0x8000u);/' 's/+ 8u) \& 0x0Fu) ^ 0x01u)/+ 8u) \& 0x0Fu))/' \
        's/4u \* sor2_r16(obj + OBJ_FRAME)/2u * sor2_r16(obj + OBJ_FRAME)/' 's/| 0x10u));/| 0x30u));/' 's/if (at == 0u) {/if (0) {/' ;;
    020BDC) printf '%s\n' 's/sor2_w8(PASS_RUNNING, 0u);/sor2_w8(PASS_RUNNING, 1u);/' 's/sor2_w16(PRIORITY, 0x8000u);/sor2_w16(PRIORITY, 0x4000u);/' \
        's/entry >= DRAW_ORDER_END - 28u/entry > DRAW_ORDER_END - 28u/' \
        's/if (sor2_r8(obj + OBJ_CHILD) == 0u) sor2_build_sprites(obj);/sor2_build_sprites(obj);/' \
        's/obj = SMALL + ((uint32_t)child << 5);/obj = SMALL + ((uint32_t)child << 4);/' 's/sor2_place_linked(LARGE + 0x100u \* i);//' \
        's/(sor2_r8(FRAME_COUNT) \& 0x01u) == 0u/(sor2_r8(FRAME_COUNT) \& 0x02u) == 0u/' ;;
    00EDDC) printf '%s\n' 's/s16(x) <= s16(X_MIN)/s16(x) < s16(X_MIN)/' 's/if (s16(x) >= s16(edge)) {/if (s16(x) > s16(edge)) {/' \
        's/x = lo;/x = (uint16_t)(lo + 1u);/' 's/(uint16_t)(rise + rise) + lo/(uint16_t)(rise + rise + 1u) + lo/' \
        's/? HELD_OFFSETS_OTHER : HELD_OFFSETS_SAME/? HELD_OFFSETS_SAME : HELD_OFFSETS_OTHER/' \
        's/if (r.on_edge != 0u) y = /if (0) y = /' 's/y = bottom;/y = (uint16_t)(bottom - 1u);/' \
        's/(hi - (uint16_t)(rise + rise))/(hi + 1u - (uint16_t)(rise + rise))/' 's/top = sor2_be16(row + 2);/top = sor2_be16(row);/' \
        's/return r;/return (sor2_area_t){r.clamped, 0u};/' ;;
    esac
}

entries=${ENTRIES:-$(grep -ho '@routine \$[0-9A-Fa-f]\{6\}' $game/*.c | cut -c11- | sort -u)}
ok=1
for e in $entries; do
    caps="$out/$e.caps"
    printf '%s route %s\n' "$e" "$(capture "$e" 1623 "$(every "$e")" 512 research/m2.2a-routes/2p-ab-brawl.txt \
        "$caps.route" --hold-life)" >> "$report"
    printf '%s join %s\n' "$e" "$(capture "$e" 2100 20 128 tests/parity/scripts/sor2_p2_join.txt \
        "$caps.join")" >> "$report"
    cat "$caps.route" "$caps.join" > "$caps"
    rm -f "$caps.route" "$caps.join"
    if "$out/sor2_parity" "$rom" "$core" "$caps" > "$out/$e.plain.txt"; then r=pass; else r=FAIL; ok=0; fi
    printf '%s plain %s: %s\n' "$e" "$r" "$(tail -n 1 "$out/$e.plain.txt")" >> "$report"
    sweeps "$e" > "$out/$e.sweeps"
    while read -r sweep; do
        # shellcheck disable=SC2086
        if "$out/sor2_parity" "$rom" "$core" "$caps" --max 128 --sweep $sweep > "$out/$e.sweep.txt"
        then r=pass; else r=FAIL; ok=0; fi
        printf '%s sweep [%s] %s: %s\n' "$e" "$sweep" "$r" "$(tail -n 1 "$out/$e.sweep.txt")" >> "$report"
    done < "$out/$e.sweeps"
    src=$(grep -l "@routine \$$e" $game/*.c)
    mutants "$e" > "$out/$e.mutants"
    while read -r expr; do
        sed "$expr" "$src" > "$out/mutant.c"
        if cmp -s "$out/mutant.c" "$src"; then
            printf '%s mutant [%s] FAIL: the expression changed nothing\n' "$e" "$expr" >> "$report"
            ok=0
            continue
        fi
        runner "$out/mutant" "$src" "$out/mutant.c" -O2
        caught=0
        if ! "$out/mutant" "$rom" "$core" "$caps" > /dev/null; then caught=1; fi
        while read -r sweep; do
            # shellcheck disable=SC2086
            if ! "$out/mutant" "$rom" "$core" "$caps" --max 128 --sweep $sweep > /dev/null; then caught=1; fi
        done < "$out/$e.sweeps"
        if [ "$caught" = 1 ]; then r="rejected"; else r="NOT REJECTED"; ok=0; fi
        printf '%s mutant [%s] %s\n' "$e" "$expr" "$r" >> "$report"
    done < "$out/$e.mutants"
    rm -f "$caps" "$out/mutant" "$out/mutant.c"
done
if [ -z "$entries" ]; then
    echo "no lifted routines" >> "$report"
    ok=0
fi
if [ "$ok" = 1 ]; then echo "parity: PASS" >> "$report"; else echo "parity: FAIL" >> "$report"; fi
cat "$report"
[ "$ok" = 1 ]
