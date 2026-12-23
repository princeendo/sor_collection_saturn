/*
 * $007A62 sor1_count_47_end_7a62: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD947 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD947 00 --setreg A0 FFFFD900
 * @mutant s/{ sor1_count_47_end(object); }/{ (void)object; }/
 * @mutant s/{ sor1_count_47_end(object); }/{ sor1_container_end(object); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_count_47_end_7a62(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007A62u, call, "sor1_count_47_end_7a62", 0u)
