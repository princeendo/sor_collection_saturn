/*
 * $0039C6 sor1_flags_expire: the object A0. No result.
 *
 * @sweep FFB859 0 0 --set8 FFB859 FF --set8 FFB85C 01 --set8 FFB858 FF --set8 FFB8D9 FF --set8 FFB8DC 01 --set8 FFB8D8 FF
 * @sweep FFB859 0 0 --set8 FFB859 01 --set8 FFB85C 02 --set8 FFB8D9 01 --set8 FFB8DC 02
 * @mutant s/0xCFu/0xEFu/
 * @mutant s/on \& 0xFEu/on \& 0xFCu/
 * @mutant s/left != 0u/left > 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_flags_expire(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0039C6u, call, "sor1_flags_expire", 0u)
