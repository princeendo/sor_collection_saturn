/*
 * $007EBE sor1_free_d100: the object A6, and Z set when one is free.
 *
 * @sweep FFFF00 0 0 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01 --set8 FFD480 01 --set8 FFD500 01 --set8 FFD580 01 --set8 FFD600 01 --set8 FFD680 01 --set8 FFD700 01 --set8 FFD780 01 --set8 FFD800 01 --set8 FFD880 01 --set8 FFD900 01 --set8 FFD980 01
 * @sweep FFFF00 0 0 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01 --set8 FFD480 01 --set8 FFD500 01 --set8 FFD580 01 --set8 FFD600 01 --set8 FFD680 01 --set8 FFD700 01 --set8 FFD780 01 --set8 FFD800 01 --set8 FFD880 01 --set8 FFD900 01 --set8 FFD980 00
 * @mutant s/0xFFD100u, 18u/0xFFD100u, 17u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    uint32_t object;
    const bool found = sor1_free_d100(&object);
    return (object & 0xFFFFFFu) == (ref->end.a[6] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x007EBEu, call, "sor1_free_d100", 0u)
