/*
 * $0011D4 sor1_options_name: no argument: the original sets D4 to 0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC4 00 --set8 FFFFC5 00
 * @sweep FFFF00 0 0 --set8 FFFFC4 00 --set8 FFFFC5 01
 * @sweep FFFF00 0 0 --set8 FFFFC4 00 --set8 FFFFC5 10
 * @sweep FFFF00 0 0 --set8 FFFFC4 00 --set8 FFFFC5 48
 * @mutant s/0x43A40003u/0x43A60003u/
 * @mutant s/i < 11u/i < 10u/
 * @mutant s/ \* 12)/ * 11)/
 * @mutant s/name\[i\] |/name[0] |/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_options_name(0u);
    return true;
}

SOR1_PARITY_ENTRY(0x0011D4u, call, "sor1_options_name", 0u)
