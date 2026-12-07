/*
 * $01A798 sor2_kind32_grab_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $20's table $0199C0), which reads no register
 * it leaves.
 *
 * @from 25250
 * @every 1
 * @sweep FFFC22 0 0 --or8 48 80
 * @sweep C5 0 0 --set8 C5 00
 * @sweep C5 0 0 --set8 C5 01
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x12u);/sor2_w16(self + OBJ_STATE, 0x14u);/
 * @mutant s/0x01A7C2u/0x01A7C4u/
 * @mutant s/!= PLAYER_HELD) return;/== PLAYER_HELD) return;/
 * @mutant s/0xFFFF8000u/0xFFFF0000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_grab_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A798u, call, "sor2_kind32_grab_state", 2u)
