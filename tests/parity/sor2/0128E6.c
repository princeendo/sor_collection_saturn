/*
 * $0128E6 sor2_kind24_land_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $011DB0), which reads no register it leaves.
 *
 * @from 113800
 * @every 1
 * @sweep 18 -2 2
 * @sweep FFFC22 0 0 --or8 1E 01 --set8 CF 05
 * @sweep FFFC22 0 0 --set8 18 00 --set8 19 02 --set8 5E 00 --set8 2E 00
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 1u/
 * @mutant s/sor2_w8(SHAKE, 0x1Fu)/sor2_w8(SHAKE, 0x0Fu)/
 * @mutant s/sor2_w16(self + OBJ_ANIM_16, 1u);//
 * @mutant s/height \& 0x80000000u/speed \& 0x80000000u/
 * @mutant s/sor2_w16(self + OBJ_MOVE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_land_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0128E6u, call, "sor2_kind24_land_state", 2u)
