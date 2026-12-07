/*
 * $01A26E sor2_kind20_airborne_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $0199C0), which reads no register it leaves.
 *
 * @from 25000
 * @every 1
 * @sweep 92 0 3
 * @sweep FFFC22 0 0 --set8 5E FF --or8 1E 01
 * @sweep FFFC22 0 0 --set8 5E FF --set8 1E 00
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/(uint16_t)(x - drift) : (uint16_t)(x + drift)/(uint16_t)(x + drift) : (uint16_t)(x - drift)/
 * @mutant s/sor2_w16(self + OBJ_HEIGHT, 0u);//
 * @mutant s/FRAME_COUNT) \& 0x04u/FRAME_COUNT) \& 0x06u/
 * @mutant s/0xFFFE8000u/0xFFFF8000u/
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) == 0u/OBJ_FLAGS_1E) \& 0x01u) != 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_airborne_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A26Eu, call, "sor2_kind20_airborne_state", 2u)
