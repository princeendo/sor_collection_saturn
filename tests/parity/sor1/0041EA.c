/*
 * $0041EA sor1_hit_data: the object A0. No result.
 *
 * @sweep FFFA43 0 0 --set8 FFFA43 01
 * @sweep FFFA43 0 0 --set8 FFFA43 00
 * @sweep FFB842 0 0 --set8 FFB842 FF --set8 FFB8C2 FF
 * @mutant s/0x0Fu) \* 3u/0x0Fu) * 2u/
 * @mutant s/\& 0xFEu) | (hit/\& 0xFFu) | (hit/
 * @mutant s/+ 3u, 1u/+ 2u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_hit_data(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0041EAu, call, "sor1_hit_data", 0u)
