/*
 * $0139D2 sor2_kind26_leap_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $012948 state $34), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 122200
 * @every 1
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x3000u/
 * @mutant s/sor2_w8(SHAKE, 0x1Fu);/sor2_w8(SHAKE, 0x1Eu);/
 * @mutant s/LAND_SOUND = 0x0426u/LAND_SOUND = 0x0427u/
 * @mutant s/OBJ_FRAME) != 2u/OBJ_FRAME) != 3u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_leap_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0139D2u, call, "sor2_kind26_leap_state", 2u)
