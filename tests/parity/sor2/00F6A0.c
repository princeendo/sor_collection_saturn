/*
 * $00F6A0 sor2_random_below: n in D0.W. Its callers read D0.W (with D0's
 * upper word, which it keeps); D0.W is compared.
 *
 * @every 12
 * @sweep FFFC22 0 0 --setreg D0 0
 * @sweep FFFC22 0 0 --setreg D0 1234
 * @mutant s/    return n == 0u ? 0u : scaled(n);/    return scaled(n);/
 * @mutant s/    return n == 0u ? 0u : scaled(n);/    return n == 0u ? 0u : scaled((uint16_t)(n \& 0xFFu));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_random_below((uint16_t)in->d[0]) == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00F6A0u, call, "sor2_random_below", 2u)
