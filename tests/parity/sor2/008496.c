/*
 * $008496 sor2_mark_player: the player in A2, the mark word in A0. Its
 * callers read D7.B, compared here.
 *
 * The sweeps force: lives -2 to 1; stage 6 with each area to $18; area
 * $14 in stages 0-8; marks with bits already set.
 *
 * @every 11
 * @sweep 82 -2 1 --set8 82 00 --set8 83 00
 * @sweep FFFC44 0 24 --step 2 --set8 FFFC42 00 --set8 FFFC43 06 --set8 FFFC44 00 --set8 FFFC45 00
 * @sweep FFFC42 0 8 --step 2 --set8 FFFC42 00 --set8 FFFC43 00 --set8 FFFC44 00 --set8 FFFC45 14
 * @sweep FFFC22 0 0 --set8 FFFC6E 55 --set8 FFFC6F 55 --set8 FFFC70 55 --set8 FFFC71 55
 * @mutant s/< 0) return false;/<= 0) return false;/
 * @mutant s/| 0x08u/| 0x04u/
 * @mutant s/AREA) == 0x14u/AREA) == 0x12u/
 * @mutant s/STAGE) == 6u/STAGE) == 4u/
 * @mutant s/sor2_w16(mark, 0u);//
 * @mutant s/| 0x02u/| 0x01u/
 * @mutant s/    return true;/    return false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t d7 = sor2_mark_player(in->a[2], in->a[0]) ? 0xFFu : (uint8_t)in->d[7];
    return d7 == (uint8_t)ref->end.d[7];
}

SOR2_PARITY_ENTRY(0x008496u, call, "sor2_mark_player", 2u)
