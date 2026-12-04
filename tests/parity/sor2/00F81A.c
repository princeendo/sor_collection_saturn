/*
 * $00F81A sor2_depth_within: D1.W, D2.W, D3.W (entered by $00F800's
 * fall-through). $00F800's caller reads C alone; it is compared.
 *
 * @every 2
 * @mutant s/(int16_t)d <= (int16_t)limit/(int16_t)d < (int16_t)limit/
 * @mutant s/half_b \* 2u)/half_b)/
 * @mutant s/half_a \* 2u +/half_a +/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool c = sor2_depth_within((uint16_t)in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3]);
    return c == ((ref->end.sr & 1u) != 0u);
}

SOR2_PARITY_ENTRY(0x00F81Au, call, "sor2_depth_within", 2u)
