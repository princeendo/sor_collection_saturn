/*
 * $00F342 sor2_pick_target_strict: $00F234 / $00F342: the enemy in A2.
 * Compared: C (none found) and, when a player is found, A0, D0.W, D1,
 * D2.W and D3.W, as its callers read them.
 *
 * @every 60
 * @sweep 20 -160 160 --step 2 --set8 DC 00 --set8 DD 00 --set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80
 * @sweep 24 -96 96 --step 2 --set8 DC 00 --set8 DD 00 --set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80
 * @sweep FFF020 -256 256 --step 4 --set8 DC 00 --set8 DD 00 --set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80
 * @sweep FFF024 -128 128 --step 2 --set8 DC 00 --set8 DD 00 --set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80 --set8 FFF049 00
 * @sweep 20 0 0 --set8 DC 00 --set8 DD 00 --set8 FFF000 00 --set8 FFF001 02 --or8 FFF049 80 --set8 FFEF00 00 --set8 FFEF01 00
 * @sweep 20 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep FFEF00 0 52 --set8 DC 00 --set8 DD 05 --set8 D8 FF --set8 D9 FF --set8 DA EF --set8 DB 00 --set8 FFEF00 00 --set8 FFEF01 00
 * @sweep 20 -160 160 --step 4
 * @sweep 24 -96 96 --step 4
 * @mutant s/state == 0x0Au || state == 0x06u/state == 0x0Au || state == 0x07u/
 * @mutant s/\& 0x80u) != 0u) \&\& in_play(PLAYER2)/\& 0x40u) != 0u) \&\& in_play(PLAYER2)/
 * @mutant s/if (sum1 <= sum2) {/if (sum1 < sum2) {/
 * @mutant s/dirs = (uint8_t)(dirs >> 2);/dirs = (uint8_t)(dirs >> 1);/
 * @mutant s/sor2_w16(self + OBJ_RECHECK, RECHECK);/sor2_w16(self + OBJ_RECHECK, 0x1Fu);/
 * @mutant s/sor2_w16(self + OBJ_RECHECK, 0u);/sor2_w16(self + OBJ_RECHECK, 1u);/
 * @mutant s/return state != 0u \&\& state < IN_PLAY_LIMIT;/return state < IN_PLAY_LIMIT;/
 * @mutant s/0x02u);$/0x01u);/
 */
#include "sor2_parity_entry.h"

static bool same_target(sor2_target_t t, const replay_result_t *ref) {
    if ((ref->end.sr & 1u) != 0u) return !t.found;
    return t.found && t.target == ref->end.a[0] && t.dist == (uint16_t)ref->end.d[0] &&
           t.dirs == ref->end.d[1] && t.dx == (uint16_t)ref->end.d[2] && t.dy == (uint16_t)ref->end.d[3];
}

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return same_target(sor2_pick_target_strict(in->a[2]), ref);
}

SOR2_PARITY_ENTRY(0x00F342u, call, "sor2_pick_target_strict", 2u)
