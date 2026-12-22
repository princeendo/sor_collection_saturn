/*
 * $004F62 sor1_flag_start: the object A0. No result.
 *
 * @sweep FFB84B 0 0 --set8 FFB84B 00 --set8 FFB8CB 00
 * @sweep FFB84B 0 0 --set8 FFB84B 02 --set8 FFB8CB 02
 * @mutant s/0x49u, 0x30u/0x49u, 0x31u/
 * @mutant s/(on \& 2u) == 0u) sor1/(on \& 1u) == 0u) sor1/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_flag_start(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004F62u, call, "sor1_flag_start", 0u)
