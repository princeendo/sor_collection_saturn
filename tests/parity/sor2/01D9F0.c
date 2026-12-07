/*
 * $01D9F0 sor2_kind44_add_shots: kind $2C in A2. Its callers read no
 * register it leaves; work RAM is compared.
 *
 * @from 110500
 * @every 1
 * @mutant s/sor2_w16(a + OBJ_ANIM, 0x001Eu);/sor2_w16(a + OBJ_ANIM, 0x001Fu);/
 * @mutant s/    (void)sor2_kind44_add_shot(a, self);/    (void)a;/
 * @mutant s/uint32_t a = sor2_kind44_add_shot(self, self);/uint32_t a = sor2_kind44_add_shot(self, self); a = sor2_kind44_add_shot(a, self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind44_add_shots(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D9F0u, call, "sor2_kind44_add_shots", 2u)
