/*
 * $00B1E2 sor2_slide_attack_state: the player in A2 and the dispatcher's
 * D3.B, from the player state dispatch ($00B47A, $00B516), which reads no
 * register it leaves.
 *
 * @route 2p-ms-air
 * @from 15290
 * @every 1
 * @unreplayable
 * @mutant s/v - SLIDE_SLOWING/v - 0x1000u/
 * @mutant s/== 0u ? x - v : x + v/== 0u ? x + v : x - v/
 * @mutant s/sor2_w8(self + OBJ_FLAG_9E, 0u);//
 * @mutant s/| 0x80u));/| 0x40u));/
 * @sweep FFFC22 0 0 --set8 4A 02 --max 32
 * @mutant s/(uint8_t)(n - 1u)/(uint8_t)(n - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_slide_attack_state(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B1E2u, call, "sor2_slide_attack_state", 2u)
