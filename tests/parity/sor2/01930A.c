/*
 * $01930A sor2_kind1e_walk_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01907E state $02), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 68500
 * @every 5
 * @sweep 20 -128 128 --step 4 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep 24 -24 24 --step 2 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 32
 * @sweep 20 -96 96 --step 4 --set8 CE 00 --set8 CF 0A --set8 D0 00 --set8 D1 00 --max 24
 * @sweep 20 -96 96 --step 4 --set8 CE 00 --set8 CF 0B --set8 D0 00 --set8 D1 00 --max 24
 * @sweep FFFC22 -400 400 --step 8 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00 --set8 CE 00 --set8 CF 02 --max 16
 * @sweep 20 -64 64 --step 4 --set8 FFEF49 00 --set8 FFF049 00 --set8 DC 00 --set8 DD 00 --max 24
 * @sweep 20 -48 48 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --max 24
 * @sweep 24 -24 24 --step 2 --set8 CE 00 --set8 CF 01 --set8 D0 00 --set8 D1 05 --max 24
 * @mutant s/STAND_OFF = 0x70u/STAND_OFF = 0x78u/
 * @mutant s/t.dist > 0xB8u/t.dist > 0xC8u/
 * @mutant s/t.dist < 0x10u/t.dist < 0x18u/
 * @mutant s/if (t.dx > 0x58u)/if (t.dx > 0x60u)/
 * @mutant s/t->dx < 0x58u/t->dx < 0x50u/
 * @mutant s/CHARGE_SOUND = 0x074Cu/CHARGE_SOUND = 0x074Bu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x22u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 * @mutant s/charge_step(self, 0xFCu)/charge_step(self, 0xFDu)/
 * @mutant s/x > 0x140/x > 0x130/
 * @mutant s/+ 0x0Fu));/+ 0x0Eu));/
 * @mutant s/t->dx <= 0x38u/t->dx <= 0x30u/
 * @mutant s/sor2_w16(self + OBJ_MOVE_D6, 0x10u);/sor2_w16(self + OBJ_MOVE_D6, 0x11u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1e_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01930Au, call, "sor2_kind1e_walk_state", 2u)
