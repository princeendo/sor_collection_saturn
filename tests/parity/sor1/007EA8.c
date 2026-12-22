/*
 * $007EA8 sor1_free_c900: the object A6, and Z set when one is free.
 *
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 00
 * @mutant s/0xFFC900u, 8u/0xFFC900u, 7u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    uint32_t object;
    const bool found = sor1_free_c900(&object);
    return (object & 0xFFFFFFu) == (ref->end.a[6] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x007EA8u, call, "sor1_free_c900", 0u)
