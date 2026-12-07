/*
 * $01B9D8 sor2_kind22_copy_body_bare: the copy in A0, the original in A2. Its callers read
 * no register it changes; work RAM is compared.
 *
 * @every 1
 * @from 37700
 * @route 1p-brawl
 * @mutant s/if (bare) sor2_w8/if (!bare) sor2_w8/
 * @mutant s/0x004Au);/0x004Cu);/
 * @mutant s/sor2_w16(dst + 0xA4u, y);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_copy_body_bare(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01B9D8u, call, "sor2_kind22_copy_body_bare", 2u)
