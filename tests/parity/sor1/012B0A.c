/*
 * $012B0A sor1_object_find: the type and group D0; the object A1, and Z set when one is found.
 *
 * @sweep FFB800 0 0 --set8 FFB800 01
 * @sweep FFB800 0 0 --set8 FFB800 01 --set8 FFB880 01 --setreg D0 00000000
 * @mutant s/== type) return true/!= type) return true/
 * @mutant s/be16(row + 2) + 1u/be16(row + 2)/
 * @mutant s/    return false;/    return true;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint32_t object;
    const bool found = sor1_object_find(in->d[0] & 0xFFFFu, (uint8_t)(in->d[0] >> 16), &object);
    return (object & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x012B0Au, call, "sor1_object_find", 0u)
