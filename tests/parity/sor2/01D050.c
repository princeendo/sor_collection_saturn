/*
 * $01D050 sor2_kind14_split_twin: the enemy in A2. Its callers read no
 * register it leaves; work RAM is compared.
 *
 * @every 1
 * @from 17000
 * @sweep FFFC22 0 0 --set8 CA 00
 * @mutant s/sor2_w32(twin + OBJ_SPEED_AA, 0x00002000u);/sor2_w32(twin + OBJ_SPEED_AA, 0x00001000u);/
 * @mutant s/sor2_w16(twin + OBJ_COUNT_D0, 0x0050u);/sor2_w16(twin + OBJ_COUNT_D0, 0x0051u);/
 * @mutant s/\& 0x0001u) + 0x003Eu)/\& 0x0001u) + 0x003Cu)/
 * @mutant s/sor2_w16(self + OBJ_FALL_92, 0x0002u);/sor2_w16(self + OBJ_FALL_92, 0x0003u);/
 * @mutant s/if (sor2_r8(self + OBJ_SPLIT) == 0u) return;/if (sor2_r8(self + OBJ_SPLIT) == 1u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind14_split_twin(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D050u, call, "sor2_kind14_split_twin", 2u)
