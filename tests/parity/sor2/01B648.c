/*
 * $01B648 sor2_kind22_copy_body_bare2: the copy in A0, the original in A2. Its callers
 * read no register it changes; work RAM is compared.
 *
 * @every 1
 * @from 117500
 * @route 1p-air
 * @mutant s/if (bare) sor2_w8/if (!bare) sor2_w8/
 * @mutant s/0x0036u);/0x0034u);/
 * @mutant s/sor2_w16(dst + 0x4Cu, x);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_copy_body_bare2(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01B648u, call, "sor2_kind22_copy_body_bare2", 2u)
