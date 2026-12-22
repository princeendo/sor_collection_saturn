/*
 * $01199E sor1_options_default: no arguments, no result.
 *
 * @sweep FFFF1A 0 0 --set8 FFFF1B 00 --set8 FFFF1D 00
 * @mutant s/0xFFFF1Au, 3u/0xFFFF1Au, 2u/
 * @mutant s/0xFFFF1Cu, 3u/0xFFFF1Cu, 2u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_options_default();
    return true;
}

SOR1_PARITY_ENTRY(0x01199Eu, call, "sor1_options_default", 0u)
