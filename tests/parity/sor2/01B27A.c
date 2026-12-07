/*
 * $01B27A sor2_kind22_copy_body: the copy in A0, the original in A2. Its callers read no
 * register it changes; work RAM is compared.
 *
 * @every 1
 * @from 97800
 * @mutant s/i < 0x80u;/i < 0x7Fu;/
 * @mutant s/0x004Au);/0x004Cu);/
 * @mutant s/- 2u));/- 1u));/
 * @mutant s/sor2_w16(dst + 0x9Cu, y);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_copy_body(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01B27Au, call, "sor2_kind22_copy_body", 2u)
