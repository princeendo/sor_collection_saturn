/*
 * $020A7A sor2_kind58_hit_state: the enemy in A2. The dispatcher reads no register it leaves.
 *
 * @from 41000
 * @every 1
 * @sweep FFFC22 0 0 --set8 80 00 --set8 81 10 --set8 8E 00 --set8 8F 10 --set8 82 00 --set8 83 01
 * @sweep FFFC22 0 0 --set8 80 00 --set8 81 10 --set8 8E 00 --set8 8F 10 --set8 82 00 --set8 83 00
 * @mutant s/if (life <= damage)/if (life < damage)/
 * @mutant s/LIFE_BAR = 0x68u/LIFE_BAR = 0x60u/
 * @mutant s/0x00050000u/0x00040000u/
 * @mutant s/0x00060000u/0x00070000u/
 * @mutant s/STATE_FLY_BACK = 0x16u/STATE_FLY_BACK = 0x14u/
 * @mutant s/\& 0x01u) != 0u)/\& 0x01u) == 0u)/
 * @mutant s/sor2_w8(self + OBJ_HIT_4A, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_hit_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x020A7Au, call, "sor2_kind58_hit_state", 2u)
