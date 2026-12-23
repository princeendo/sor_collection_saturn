/*
 * $006C66 sor1_count_47_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 00 --setreg A0 FFFFD900
 * @mutant s/(object + 0x47u) - 1u/(object + 0x47u) - 2u/
 * @mutant s/if (left == 0u) sor1_container_end/if (left == 1u) sor1_container_end/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_count_47_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006C66u, call, "sor1_count_47_end", 0u)
