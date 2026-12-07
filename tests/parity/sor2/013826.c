/*
 * $013826 sor2_kind26_held_behind: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948 state $0E), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * Breaking free (+$CC below 0 while the holder is in state $1C) ends with
 * sound $022E, which takes the Z80 bus: no replay finishes that path
 * (@unreplayable), so it has no check.
 *
 * @from 61600
 * @every 1
 * @unreplayable
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x12u);/sor2_w16(self + OBJ_STATE, 0x14u);/
 * @mutant s/THROWN_ANIMS = 0x013854u/THROWN_ANIMS = 0x013856u/
 * @mutant s/HOLDER_GRAB_STATE = 0x1Cu/HOLDER_GRAB_STATE = 0x1Eu/
 * @mutant s/OBJ_CC) - 1u)/OBJ_CC) - 2u)/
 * @mutant s/holder + OBJ_FLAGS_49) \& 0x20u/holder + OBJ_FLAGS_49) \& 0x10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_held_behind(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x013826u, call, "sor2_kind26_held_behind", 2u)
