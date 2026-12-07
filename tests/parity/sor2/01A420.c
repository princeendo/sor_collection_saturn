/*
 * $01A420 sor2_kind20_drop_to_floor: the enemy in A2. Its caller, the enemy
 * dispatcher's table, reads no register it leaves; work RAM is compared.
 *
 * The sweeps: the height about 0 with no speed (landing or not); hit and
 * held (+$49 bits 2 and 4).
 *
 * @every 1
 * @from 90700
 * @sweep 5E -2 2 --set8 2E 00 --set8 2F 00
 * @sweep FFFC22 0 0 --or8 49 04
 * @sweep FFFC22 0 0 --or8 49 10
 * @mutant s/set_anim(self, 0x20u)/set_anim(self, 0x22u)/
 * @mutant s/OBJ_STATE, 0x26u)/OBJ_STATE, 0x24u)/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, 0u);/sor2_w32(self + OBJ_HEIGHT, 0u);/
 * @mutant s/speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u/speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00003000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_drop_to_floor(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A420u, call, "sor2_kind20_drop_to_floor", 2u)
