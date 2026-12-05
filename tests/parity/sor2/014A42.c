/*
 * $014A42 sor2_kind12_enter_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state $20) or $01446A's jump; neither
 * reads a register it leaves.
 *
 * @every 1
 * @sweep D0 0 0 --set8 D0 00 --set8 D1 00 --set8 D2 00 --set8 D3 08 --or8 C0 01 --or8 CE 01
 * @sweep D2 0 7 --set8 D0 00 --set8 D1 00 --set8 D2 00 --set8 D3 00
 * @mutant s/step == 8u/step == 7u/
 * @mutant s/FADE_COLOURS, 0x20u/FADE_COLOURS, 0x40u/
 * @mutant s/(uint16_t)(7u - step)/(uint16_t)(6u - step)/
 * @mutant s/0x00008000u/0x00004000u/
 * @mutant s/OBJ_STATE, 0x1Au/OBJ_STATE, 0x1Cu/
 * @mutant s/(wait \& 0x8000u) == 0u/wait != 0u/
 * @mutant s/sor2_w8(self + OBJ_LIFTING, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_enter_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x014A42u, call, "sor2_kind12_enter_state", 2u)
