/*
 * $006368 sor1_count_end_6368: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD956 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 02 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD956 00 --setreg A0 FFFFD900
 * @mutant s/{ sor1_count_end(object); }/{ (void)object; }/
 * @mutant s/{ sor1_count_end(object); }/{ sor1_object_end(object); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_count_end_6368(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006368u, call, "sor1_count_end_6368", 0u)
