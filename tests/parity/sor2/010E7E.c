/*
 * $010E7E sor2_item_thrown_flat: the object in A2 (state 6), from the item
 * pass ($010AF0), which reads no register it leaves; work RAM is compared.
 * Sweeps: the count +$2E at 1 (it lands); its X moved (walls and hits);
 * its X speed's high word over -8 to 8.
 *
 * @every 1
 * @nohold-every 1
 * @sweep 2E 0 0 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 01
 * @sweep 20 -512 512 --step 64
 * @sweep 2A -8 8 --step 4
 * @mutant s/if (sor2_r8(self + OBJ_FREEZE) != 0u) {/if (sor2_r8(self + OBJ_FREEZE) == 0u) {/
 * @mutant s/const uint32_t count = sor2_r32(self + OBJ_SPEED_Z) - 1u;/const uint32_t count = sor2_r32(self + OBJ_SPEED_Z) - 2u;/
 * @mutant s/sor2_w16(self + OBJ_ANIM, 0x14u);/sor2_w16(self + OBJ_ANIM, 0x15u);/
 * @mutant s/(int32_t)(0u - sor2_r32(self + OBJ_SPEED_X)) >> 2)/(int32_t)(0u - sor2_r32(self + OBJ_SPEED_X)) >> 1)/
 * @mutant s/SOUND_WALL = 0x042Au/SOUND_WALL = 0x042Bu/
 * @mutant s/sor2_w16(self + OBJ_STATE, 8u);/sor2_w16(self + OBJ_STATE, 10u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_thrown_flat(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x010E7Eu, call, "sor2_item_thrown_flat", 2u)
