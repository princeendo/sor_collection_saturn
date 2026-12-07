/*
 * $018D9A sor2_part_setup: the part in A0, X in D5 and Y in D6 (longs).
 * Its callers read A0, which it keeps; work RAM is compared.
 *
 * @every 1
 * @from 17000
 * @mutant s/0x06E0u/0x06E1u/
 * @mutant s/sor2_w32(obj + OBJ_Y, y);//
 * @mutant s/\& ~0x10u));/\& ~0x08u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_part_setup(in->a[0], in->d[5], in->d[6]);
    return true;
}

SOR2_PARITY_ENTRY(0x018D9Au, call, "sor2_part_setup", 0u)
