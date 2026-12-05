/*
 * $00E390 sor2_count_free_effects: no arguments. Its callers read D0.W, compared.
 *
 * @every 1
 * @join-every 1
 * @mutant s/if (sor2_r16(slot) == 0u) n++;/if (sor2_r16(slot) != 0u) n++;/
 * @mutant s/13u \* 0x20u/12u * 0x20u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_count_free_effects() == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00E390u, call, "sor2_count_free_effects", 2u)
