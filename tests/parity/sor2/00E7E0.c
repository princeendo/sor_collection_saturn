/*
 * $00E7E0 sor2_enemy_defeated: the enemy in A2. Its dispatcher reads no register it leaves; work RAM is compared. Sound $020B takes the Z80 bus (@unreplayable).
 *
 * @every 64
 * @unreplayable
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/sor2_w16(self + OBJ_3A, 0x3Cu);/sor2_w16(self + OBJ_3A, 0x3Du);/
 * @mutant s/sor2_w16(self + OBJ_STATE, 8u);/sor2_w16(self + OBJ_STATE, 6u);/
 * @mutant s/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);/sor2_w32(self + OBJ_SPEED_Y, 0xFFFE0000u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_defeated(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E7E0u, call, "sor2_enemy_defeated", 2u)
