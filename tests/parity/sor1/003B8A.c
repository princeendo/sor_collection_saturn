/*
 * $003B8A sor1_solid_find: the object A0; the solid A1, and Z clear when it stops the object.
 *
 * @sweep FFD97A 0 0 --set8 FFD97A 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB900 45 --set8 FFB91F 01 --set8 FFB93A 01 --setreg A0 FFFFB800
 * @mutant s/i < 66u/i < 1u/
 * @mutant s/0x3Au) \& 1u/0x3Au) \& 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint32_t solid;
    const bool found = sor1_solid_find(in->a[0], &solid);
    return (solid & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003B8Au, call, "sor1_solid_find", 0u)
