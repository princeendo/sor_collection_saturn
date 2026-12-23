/*
 * $00B17E sor1_object_end: the object A0. No result.
 *
 * @sweep FFFF00 0 0  --setreg A0 FFFFD900
 * @mutant s/{ sor1_object_clear(object); }/{ sor1_object_clear(object + 0x80u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_object_end(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B17Eu, call, "sor1_object_end", 0u)
