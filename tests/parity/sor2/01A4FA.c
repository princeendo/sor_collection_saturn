/*
 * $01A4FA sor2_kind20_drop_grab: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0 state $28), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 24900
 * @every 1
 * @sweep 5E 0 0 --set8 5E 00 --set8 5F 00
 * @sweep 5E 0 0 --set8 5E 00 --set8 5F 00 --or8 0F 01
 * @sweep 20 -64 64 --step 2 --set8 5E 00 --set8 5F 00 --max 32
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/GRAB_RANGE = 0x1Fu/GRAB_RANGE = 0x2Fu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x26u);/sor2_w16(self + OBJ_STATE, 0x24u);/
 * @mutant s/sor2_w16(self + OBJ_D0, 0x0Fu);/sor2_w16(self + OBJ_D0, 0x0Eu);/
 * @mutant s/\& 1u) ^ 1u)/\& 1u) ^ 0u)/
 * @mutant s/(sor2_r8(obj + OBJ_FLAGS_49) \& 0x80u) == 0u ||//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_drop_grab(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A4FAu, call, "sor2_kind20_drop_grab", 2u)
