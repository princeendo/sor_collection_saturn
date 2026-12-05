/*
 * $011D86 $sor2_item_drop_out: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 1
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, h);/sor2_w32(self + OBJ_HEIGHT, h + 1u);/
 * @mutant s/const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;/const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz + GRAVITY;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_drop_out(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011D86u, call, "sor2_item_drop_out", 2u)
