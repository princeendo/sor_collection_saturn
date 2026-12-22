/*
 * $004F4C sor1_flag_expire: the object A0. No result.
 *
 * @sweep FFB84B 0 0 --set8 FFB84B FF --set8 FFB849 01 --set8 FFB8CB FF --set8 FFB8C9 01
 * @sweep FFB84B 0 0 --set8 FFB84B FD --set8 FFB849 01 --set8 FFB8CB FD --set8 FFB8C9 01
 * @mutant s/on \& 0xFDu/on \& 0xFCu/
 * @mutant s/(on \& 2u) == 0u) return/(on \& 1u) == 0u) return/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_flag_expire(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x004F4Cu, call, "sor1_flag_expire", 0u)
