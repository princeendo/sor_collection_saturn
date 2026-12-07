/*
 * $018F9E sor2_part_unmark: the slot in A0, which it keeps. Its
 * callers read nothing else; work RAM is compared.
 *
 * @every 1
 * @from 17000
 * @sweep 1E 0 0 --or8 1E 01
 * @sweep 1E 0 0 --set8 1E 00
 * @mutant s/(f \& 0x01u) != 0u/(f \& 0x02u) != 0u/
 * @mutant s/f \& ~0x10u/f \& ~0x20u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_part_unmark(in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x018F9Eu, call, "sor2_part_unmark", 0u)
