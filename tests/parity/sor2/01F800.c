/*
 * $01F800 sor2_kind32_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01F626 state $02), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 124800
 * @every 1
 * @sweep 20 -160 160 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep 24 -24 24 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep 20 -96 96 --step 4 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 00 --max 24
 * @sweep D0 0 0 --set8 CE 00 --set8 CF 09 --set8 D0 00 --set8 D1 00 --max 64
 * @sweep D0 0 0 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 00 --max 64
 * @sweep D0 0 0 --set8 CE 00 --set8 CF 0C --set8 D0 00 --set8 D1 00 --max 64
 * @sweep FFFC22 0 0 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --max 64
 * @sweep 20 -64 64 --step 4 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --max 24
 * @sweep 20 -48 48 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --max 24
 * @sweep 24 -24 24 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --max 24
 * @mutant s/STAND_OFF = 0x80u/STAND_OFF = 0x70u/
 * @mutant s/WALK_ANIM = 0x46u/WALK_ANIM = 0x44u/
 * @mutant s/t.dist < 0x20u/t.dist < 0x18u/
 * @mutant s/t.dist > 0xB8u/t.dist > 0xC8u/
 * @mutant s/t->dx < 0x44u/t->dx < 0x40u/
 * @mutant s/t->dx < 0x82u/t->dx < 0x80u/
 * @mutant s/< 0x18u ||/< 0x10u ||/
 * @mutant s/t->dx < 0xC8u)))/t->dx < 0xB0u)))/
 * @mutant s/sor2_w8(self + OBJ_C8, sor2_r8(self + OBJ_HOLD_TIME));//
 * @mutant s/self + 0xC4u/self + 0xC3u/
 * @mutant s/DASH_SOUND = 0x074Eu/DASH_SOUND = 0x074Fu/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D0, 0x0Fu);/sor2_w16(self + OBJ_MOVE_D0, 0x0Eu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01F800u, call, "sor2_kind32_walk_state", 2u)
