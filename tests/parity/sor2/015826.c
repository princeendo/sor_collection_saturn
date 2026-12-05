/*
 * $015826 sor2_barbon_guard: Barbon in A2, from his state table
 * (the pass reads nothing it leaves); work RAM is compared.
 *
 * @every 1
 * @mutant s/ANIM_ID, 0xFFFFu/ANIM_ID, 0xFFFEu/
 * @mutant s/0x00030000u/0x00030001u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_barbon_guard(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x015826u, call, "sor2_barbon_guard", 2u)
