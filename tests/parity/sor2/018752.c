/*
 * $018752 sor2_kind1a_walk_state: the enemy in A2. Its caller, the enemy
 * dispatcher's table, reads no register it leaves; work RAM is compared.
 *
 * The sweeps: no strict target (the count +$DC run out, the players'
 * +$49 cleared); no player in play with move kinds 0, 1 and 2 and a
 * count of 5, and kind 0 with a count of 1 ($00F088); each move kind 0 to
 * $0B with the count +$D0 run out, so each decides anew; the decisions
 * at levels +$DF 3 to 6 and with the players off the ground; the depth
 * +$24 and X +$20 moved for the reach checks, the last with the players'
 * animations $30 and $20 and the odds +$FE, +$FF at 0 (kind 4 or 3).
 *
 * No mutant on far_attack's level 5 test: only level 6 and up reach it
 * (decide's test before it), so it always passes.
 *
 * @every 10
 * @from 21600
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF49 00 --set8 FFF049 00
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 02 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 01
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 02 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 03 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 04 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 05 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 06 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 07 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 08 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 05
 * @sweep FFFC22 0 0 --set8 DF 03 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 03 --set8 FFEF5E 01 --set8 FFF05E 01 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 04 --set8 FFEF5E 01 --set8 FFF05E 01 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 05 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 06 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 06 --set8 FE 00 --set8 FF 00 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep FFFC22 0 0 --set8 DF 06 --set8 FE FF --set8 FF FF --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep 24 -12 12 --set8 CE 00 --set8 CF 01
 * @sweep 24 -12 12 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 05
 * @sweep 20 -128 128 --step 3 --max 32 --set8 DF 06 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep 20 -128 128 --step 3 --max 32 --set8 CE 00 --set8 CF 01
 * @sweep 20 -128 128 --step 3 --max 32 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 05
 * @sweep 20 -128 128 --step 3 --max 32 --set8 DF 06 --set8 FE 00 --set8 FF 00 --set8 FFEF0E 00 --set8 FFEF0F 30 --set8 FFF00E 00 --set8 FFF00F 30 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @sweep 20 -128 128 --step 3 --max 32 --set8 DF 06 --set8 FE 00 --set8 FF 00 --set8 FFEF0E 00 --set8 FFEF0F 20 --set8 FFF00E 00 --set8 FFF00F 20 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00
 * @mutant s/t.dist > 0xB8u/t.dist > 0xA8u/
 * @mutant s/t.dy > 7u || (sor2_r8/t.dy > 6u || (sor2_r8/
 * @mutant s/t.dx < 0x38u/t.dx < 0x30u/
 * @mutant s/OBJ_LEVEL) >= 4u/OBJ_LEVEL) >= 3u/
 * @mutant s/OBJ_LEVEL) >= 6u/OBJ_LEVEL) >= 5u/
 * @mutant s/t.dx < 0x6Eu/t.dx < 0x60u/
 * @mutant s/t->dx < 0x6Eu/t->dx < 0x60u/
 * @mutant s/t->dy <= 6u/t->dy <= 7u/
 * @mutant s/t->dx > 0x44u/t->dx > 0x40u/
 * @mutant s/OBJ_ANIM) < 0x30u/OBJ_ANIM) < 0x20u/
 * @mutant s/t->dy > 1u ?/t->dy > 2u ?/
 * @mutant s/+ 0x0Fu));/+ 0x10u));/
 * @mutant s/stand_off(self, 0x98u)/stand_off(self, 0x90u)/
 * @mutant s/OBJ_STATE, 0x16u)/OBJ_STATE, 0x14u)/
 * @mutant s/OBJ_STATE, 0x18u)/OBJ_STATE, 0x14u)/
 * @mutant s/OBJ_STATE, 0x1Au)/OBJ_STATE, 0x14u)/
 * @mutant s/OBJ_STATE, 0x1Cu)/OBJ_STATE, 0x14u)/
 * @mutant s/OBJ_STATE, 0x1Eu)/OBJ_STATE, 0x14u)/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);//
 * @mutant s/sor2_enemy_walk_step(self, 4u)/sor2_enemy_walk_step(self, 2u)/
 * @mutant s/!= 1u) {/!= 2u) {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1a_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x018752u, call, "sor2_kind1a_walk_state", 2u)
