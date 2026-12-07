/*
 * $01265A sor2_kind24_leap_attack: the enemy in A2, the dispatcher's
 * D3.B. The dispatcher reads no register it leaves; work RAM and the
 * sound requests are compared.
 *
 * @every 1
 * @from 76240
 * @mutant s/0xFFFB0000u/0xFFFC0000u/
 * @mutant s/0x0029u/0x0028u/
 * @mutant s/if (dx < 0x0020u) {/if (dx < 0x0010u) {/
 * @mutant s/sor2_w16(self + OBJ_PHASE, 0x0005u);/sor2_w16(self + OBJ_PHASE, 0x0004u);/
 * @mutant s/t.dist <= 0x0028u/t.dist <= 0x0080u/
 * @mutant s/!= 0x0002u) return;/!= 0x0003u) return;/
 * @mutant s/(ways \& 0x01u) != 0u)/(ways \& 0x01u) == 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_leap_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01265Au, call, "sor2_kind24_leap_attack", 2u)
