/*
 * $01783C sor2_kind34_walk_about_state: the enemy in A2. The dispatcher
 * reads no register it leaves.
 *
 * @from 42400
 * @every 1
 * @sweep 20 -240 240 --step 8 --max 8
 * @sweep FFFCDA 0 65520 --step 4095 --max 8
 *
 * The next two lines force a decision (move kind 0, +$D0 0, +$DC 0 so the
 * strict target is picked anew) with the camera at 0, player 1 at X $20,
 * Y $100, a candidate (+$49 $80) on the ground, player 2 $300 below, and
 * the enemy at player 1 plus the swept X: level with it (dX 0 to $F8,
 * every distance rule up to $F0), then $10 below (|dX| + |dY| about $1E).
 * The mutant "dx < 0x104" of wave 2 was equivalent: dX at most |dX| +
 * |dY|, which is at most $F0 there. The last line puts the enemy $80
 * to the right of a player in animation 0 and sweeps the random state
 * (a slide or a dash).
 * @sweep 20 0 248 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DC 00 --set8 DD 00 --set8 20 00 --set8 21 20 --set8 24 01 --set8 25 00 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 20 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFF024 04 --set8 FFF025 00 --max 8
 * @sweep 20 0 32 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DC 00 --set8 DD 00 --set8 20 00 --set8 21 20 --set8 24 01 --set8 25 10 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 20 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFF024 04 --set8 FFF025 00 --max 8
 * @sweep FFFCDA 0 65535 --step 1021 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 DC 00 --set8 DD 00 --set8 20 00 --set8 21 A0 --set8 24 01 --set8 25 00 --set8 FFFC22 00 --set8 FFFC23 00 --set8 FFEF20 00 --set8 FFEF21 20 --set8 FFEF24 01 --set8 FFEF25 00 --set8 FFEF49 80 --set8 FFEF5E 00 --set8 FFEF5F 00 --set8 FFEF50 00 --set8 FFEF51 00 --set8 FFF024 04 --set8 FFF025 00 --set8 FFEF0E 00 --set8 FFEF0F 00 --max 2
 * @mutant s/t->dist > 0xF0u/t->dist > 0xE0u/
 * @mutant s/t->dx < 0x32u/t->dx < 0x30u/
 * @mutant s/sor2_random() >= 0x8000u/sor2_random() >= 0x4000u/
 * @mutant s/0x00003000u/0x00002000u/
 * @mutant s/< 0x68u) {/< 0x60u) {/
 * @mutant s/STATE_KICK = 0x30u/STATE_KICK = 0x32u/
 * @mutant s/STATE_CHARGE = 0x18u/STATE_CHARGE = 0x1Au/
 * @mutant s/t.dist < 0x1Eu/t.dist < 0x1Cu/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 6u);/sor2_w16(self + OBJ_MOVE_D0, 5u);/
 * @mutant s/(sor2_random_below(4u) + 2u)/(sor2_random_below(4u) + 3u)/
 * @mutant s/OBJ_ODDS_E1)) {/OBJ_ODDS_E2)) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_walk_about_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01783Cu, call, "sor2_kind34_walk_about_state", 2u)
