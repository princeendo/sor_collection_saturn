/*
 * $00EDDC sor2_move_in_area: $00EDDC: the object in A2. Its callers
 * test D5.B (X clamped) and D3.B (an edge set X), which it returns; the
 * enemy pass's caller reads the D6.W and D7.W it leaves (the stage
 * frame's area flow), which it returns too. All four are compared here.
 *
 * @every 160
 * @sweep 40 -2048 2048 --step 16
 * @sweep 44 -512 512 --step 4
 * @sweep 20 -4096 4096 --step 32
 * @sweep 24 -512 512 --step 4 --poke 44 -1
 * @sweep 40 -2048 2048 --step 8 --set8 FFFC43 00 --set8 FFFC45 02 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 44 -512 512 --step 4 --poke 44 -1 --set8 FFFC43 00 --set8 FFFC45 02 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 -256 --set8 FFFC43 00 --set8 FFFC45 02 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 256 --set8 FFFC43 00 --set8 FFFC45 02 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 40 -2048 2048 --step 8 --set8 FFFC43 00 --set8 FFFC45 0C --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 44 -512 512 --step 4 --poke 44 -1 --set8 FFFC43 00 --set8 FFFC45 0C --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 -256 --set8 FFFC43 00 --set8 FFFC45 0C --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 256 --set8 FFFC43 00 --set8 FFFC45 0C --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 40 -2048 2048 --step 8 --set8 FFFC43 08 --set8 FFFC45 06 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 44 -512 512 --step 4 --poke 44 -1 --set8 FFFC43 08 --set8 FFFC45 06 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 -256 --set8 FFFC43 08 --set8 FFFC45 06 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 256 --set8 FFFC43 08 --set8 FFFC45 06 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 40 -2048 2048 --step 8 --set8 FFFC43 04 --set8 FFFC45 08 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 44 -512 512 --step 4 --poke 44 -1 --set8 FFFC43 04 --set8 FFFC45 08 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 -256 --set8 FFFC43 04 --set8 FFFC45 08 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 24 -256 256 --step 2 --poke 40 256 --set8 FFFC43 04 --set8 FFFC45 08 --set8 FFFC42 0 --set8 FFFC44 0
 * @sweep 40 -8192 8192 --step 64 --or8 49 20 --set8 86 FF --set8 87 FF --set8 88 F0 --set8 89 00
 * @mutant s/s16(x) <= s16(X_MIN)/s16(x) < s16(X_MIN)/
 * @mutant s/if (s16(x) >= s16(edge)) {/if (s16(x) > s16(edge)) {/
 * @mutant s/x = lo;/x = (uint16_t)(lo + 1u);/
 * @mutant s/(uint16_t)(rise + rise) + lo/(uint16_t)(rise + rise + 1u) + lo/
 * @mutant s/? HELD_OFFSETS_OTHER : HELD_OFFSETS_SAME/? HELD_OFFSETS_SAME : HELD_OFFSETS_OTHER/
 * @mutant s/if (r.on_edge != 0u) y = /if (0) y = /
 * @mutant s/y = bottom;/y = (uint16_t)(bottom - 1u);/
 * @mutant s/(hi - (uint16_t)(rise + rise))/(hi + 1u - (uint16_t)(rise + rise))/
 * @mutant s/top = sor2_be16(row + 2);/top = sor2_be16(row);/
 * @mutant s/return r;/return (sor2_area_t){r.clamped, 0u, r.d6, r.d7};/
 * @mutant s/r.d6 = sor2_be16(row + 4);/r.d6 = sor2_be16(row + 2);/
 * @mutant s/r.d6 = sor2_be16(row + 0x0A);/r.d6 = flags;/
 * @mutant s/r.d7 = step;/r.d7 = 0u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_area_t r = sor2_move_in_area(in->a[2]);
    return r.clamped == (uint8_t)ref->end.d[5] && r.on_edge == (uint8_t)ref->end.d[3] &&
           r.d6 == (uint16_t)ref->end.d[6] && r.d7 == (uint16_t)ref->end.d[7];
}

SOR2_PARITY_ENTRY(0x00EDDCu, call, "sor2_move_in_area", 2u)
