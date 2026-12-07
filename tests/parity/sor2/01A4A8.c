/*
 * $01A4A8 sor2_kind32_rise: enemy kind $20 in A2 and the dispatcher's
 * D3.B, from its state table (the pass reads nothing it leaves); work
 * RAM and the port writes are compared.
 *
 * @every 1
 * @from 101900
 * @sweep 0E 0 1 --max 32
 * @sweep FFFC22 0 0 --set8 D0 00 --set8 D1 01 --max 32
 * @sweep FFFC22 0 0 --set8 4A 02 --max 16
 * @sweep 20 -400 400 --step 100 --max 16
 * @mutant s/0xFFFFE000u/0xFFFFD000u/
 * @mutant s/+ 0x4000u/+ 0x3000u/
 * @mutant s/OBJ_FACING) \& 1u) == 0u/OBJ_FACING) \& 1u) != 0u/
 * @mutant s/if (left != 0u \&\& !sor2_off_screen_x(self)) return;/if (left != 0u) return;/
 * @mutant s/if (left != 0u \&\& /if (left != 1u \&\& /
 * @mutant s/(wait - 1u)/(wait - 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_rise(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A4A8u, call, "sor2_kind32_rise", 2u)
