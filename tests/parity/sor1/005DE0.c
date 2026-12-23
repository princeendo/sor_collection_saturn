/*
 * $005DE0 sor1_count_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD956 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 00 --setreg A0 FFFFD900
 * @mutant s/object + 0x56u, 0xFFu/object + 0x56u, 0xFEu/
 * @mutant s/if (sor1_r8(object + 0x56u) == 0u) sor1_object_end/if (sor1_r8(object + 0x56u) == 1u) sor1_object_end/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_count_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x005DE0u, call, "sor1_count_end", 0u)
