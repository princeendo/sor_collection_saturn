/*
 * $00BA40 sor1_scroll_b_add: the value D0, the lines D1. No result.
 *
 * @mutant s/+ delta/- delta/
 * @mutant s/(lines >> 16) + 1u; left != 0u; left--, at += 4u) sor1_w16(at, sor1_r16/(lines >> 16); left != 0u; left--, at += 4u) sor1_w16(at, sor1_r16/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_scroll_b_add((uint16_t)in->d[0], in->d[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x00BA40u, call, "sor1_scroll_b_add", 0u)
