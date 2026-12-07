/*
 * $01BDBE sor2_kind22_jump_fall: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $01A976 state $30),
 * which reads no register it leaves.
 * Hits on a player request a $02xx sound, which reads the Z80 bus in
 * the driver; those captures replay and are compared since 2026-12-07,
 * with the fall and landing after the hit test.
 *
 * @from 41700
 * @every 1
 * @sweep 5E -8 8 --max 32
 * @mutant s/GRAVITY = 0x6000u/GRAVITY = 0x5000u/
 * @mutant s/STATE_LANDED = 0x2Eu/STATE_LANDED = 0x30u/
 * @mutant s/ANIM_LANDED = 0x06u/ANIM_LANDED = 0x04u/
 * @mutant s/sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));//
 * @mutant s/if ((height \& 0x80000000u) != 0u) return;/if ((height \& 0x80000000u) == 0u) return;/
 * @mutant s/sor2_w32(self + OBJ_SPEED_2A, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_jump_fall(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01BDBEu, call, "sor2_kind22_jump_fall", 2u)
