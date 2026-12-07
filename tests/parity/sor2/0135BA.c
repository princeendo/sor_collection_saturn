/*
 * $0135BA sor2_kind26_attack_end: the enemy in A2, the dispatcher's D3.B.
 * The dispatcher reads no register it leaves; work RAM and the sound
 * requests are compared.
 *
 * @every 1
 * @unreplayable
 * @from 61510
 * @mutant s/OBJ_FLAGS_1E) \& 0x01u) == 0u/OBJ_FLAGS_1E) \& 0x02u) == 0u/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x0002u);/sor2_w16(self + OBJ_STATE, 0x0004u);/
 * @mutant s/if (sor2_kind24_wait(self)) return;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind26_attack_end(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x0135BAu, call, "sor2_kind26_attack_end", 2u)
