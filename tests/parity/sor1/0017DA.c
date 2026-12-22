/*
 * $0017DA sor1_select_blink: no arguments, no result.
 *
 * @sweep FFF901 0 0 --set8 FFF900 00 --set8 FFF901 01
 * @sweep FFF901 0 0 --set8 FFF900 00 --set8 FFF901 01 --set8 FFF903 01
 * @mutant s/300u : 8u/8u : 300u/
 * @mutant s/phase ^ 1u/phase ^ 2u/
 * @mutant s/0x001800u/0x001801u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_select_blink();
    return true;
}

SOR1_PARITY_ENTRY(0x0017DAu, call, "sor1_select_blink", 0u)
