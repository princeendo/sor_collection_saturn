/*
 * $01CB44 sor2_twin_copy: the copy in A0, the original in A2. Its callers
 * read no register it changes; work RAM is compared.
 *
 * @every 1
 * @from 16000
 * @sweep 0E 0 1
 * @mutant s/i < OBJECT_WORDS;/i < OBJECT_WORDS - 1u;/
 * @mutant s/0x0001u) | ANIM_TWIN/0x0000u) | ANIM_TWIN/
 * @mutant s/STATE_TWIN = 0x44u/STATE_TWIN = 0x46u/
 * @mutant s/sor2_w8(dst + OBJ_LINKED, (uint8_t)(sor2_r8(dst + OBJ_LINKED) \& ~0x01u));//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_twin_copy(in->a[0], in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01CB44u, call, "sor2_twin_copy", 2u)
