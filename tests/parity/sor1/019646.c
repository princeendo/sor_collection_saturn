/*
 * $019646 sor1_make_48: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 01 --set8 FFD280 01 --set8 FFD300 01 --set8 FFD380 01 --set8 FFD400 01 --set8 FFD480 01 --set8 FFD500 01 --set8 FFD580 01 --set8 FFD600 01 --set8 FFD680 01 --set8 FFD700 01 --set8 FFD780 01 --set8 FFD800 01 --set8 FFD880 01 --set8 FFD900 01 --set8 FFD980 01
 * @sweep FFFF00 0 0 --set8 FFD100 00
 * @mutant s/0x48u); *$/0x49u);/
 * @mutant s/if (sor1_free_d100(\&object))/(void)sor1_free_d100(\&object);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    (void)in;
    sor1_make_48();
    return true;
}

SOR1_PARITY_ENTRY(0x019646u, call, "sor1_make_48", 0u)
