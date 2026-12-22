/*
 * $010526 sor1_pads_ignore: no arguments, no result.
 *
 * @sweep FFFC04 0 0 --set8 FFFC04 12 --set8 FFFC05 34 --set8 FFFC08 56 --set8 FFFC09 78
 * @mutant s/0xFFFC04u, 0xFF00u/0xFFFC04u, 0x0000u/
 * @mutant s/0xFFFC08u, 0xFF00u/0xFFFC08u, 0x0000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_pads_ignore();
    return true;
}

SOR1_PARITY_ENTRY(0x010526u, call, "sor1_pads_ignore", 0u)
