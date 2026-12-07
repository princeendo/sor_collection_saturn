/*
 * $012C00 sor2_kind38_walk_state: kind $26 in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. Captures
 * through a $02xx sound request (which polls the Z80 bus in the driver)
 * replay like the rest. The sweeps run each move kind
 * (+$CE 0-$0D) with the count run out, and the decision with +$D0 0. The
 * boundary mutants move each limit well inside its range: no capture sits
 * on a limit. No capture has a strict target missing with a player in
 * state $0A, and none reaches the distance tests ($012E92, $012EB4) at
 * $16-$3C, so those tests have no mutant.
 *
 * @from 60000
 * @every 4
 * @sweep CE 0 13 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --max 8
 * @sweep CE 0 13 --set8 CE 00 --set8 CF 00 --set8 D0 00 --set8 D1 00 --set8 C1 01 --max 8
 * @sweep FFFC22 0 0 --set8 CB 00 --max 16
 * @mutant s/if (t.dist > 0xB8u) {/if (t.dist > 0x40u) {/
 * @mutant s/t->dy <= 6u \&\& t->dx < 0xA0u/t->dy <= 0x40u \&\& t->dx < 0xA0u/
 * @mutant s/sor2_w16(self + OBJ_SPEED, 0x10u);/sor2_w16(self + OBJ_SPEED, 0x11u);/
 * @mutant s/(sor2_random_below(0x14u) + 0x0Fu)/(sor2_random_below(0x14u) + 0x0Eu)/
 * @mutant s/(sor2_random_below(2u) + 2u)/(sor2_random_below(2u) + 3u)/
 * @mutant s/(0x12u - sor2_r8(self + OBJ_LEVEL))/(0x13u - sor2_r8(self + OBJ_LEVEL))/
 * @mutant s/sor2_enemy_stand_off(self, 0x80u)/sor2_enemy_stand_off(self, 0x81u)/
 * @mutant s/sor2_w16(self + OBJ_SPEED, 0x0Cu);/sor2_w16(self + OBJ_SPEED, 0x0Du);/
 * @mutant s/sor2_w8(self + OBJ_CC, 0x0Fu);/sor2_w8(self + OBJ_CC, 0x0Eu);/
 * @mutant s/sor2_w8(self + OBJ_C6, 4u);/sor2_w8(self + OBJ_C6, 5u);/
 * @mutant s/t.dx < 0x2Du) {/t.dx < 0x10u) {/
 * @mutant s/(sor2_enemy_way8(self) ^ 4u)/(sor2_enemy_way8(self) ^ 2u)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x2Cu);/sor2_w16(self + OBJ_STATE, 0x2Eu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_walk_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x012C00u, call, "sor2_kind38_walk_state", 2u)
