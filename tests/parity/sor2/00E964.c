/*
 * $00E964 sor2_enemy_knocked_down: the enemy in A2. Its dispatcher reads no register it leaves; work RAM and the sound requests are compared.
 *
 * @every 136
 * @unreplayable
 * @sweep 80 0 64 --step 8 --set8 80 00 --set8 81 00 --set8 8E 00 --set8 8F 20 --set8 48 80 --set8 82 00 --set8 83 00 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 4A 00
 * @sweep 80 0 64 --step 8 --set8 80 00 --set8 81 00 --set8 8E 00 --set8 8F 20 --set8 48 80 --set8 82 00 --set8 83 02 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 4A 00
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 08 --or8 1E 01 --or8 DE 08
 * @sweep FFFC22 0 0 --set8 4A 00 --set8 48 08 --or8 1E 01 --set8 DE 00
 * @sweep 5E -2 1 --set8 4A 00 --set8 5E 00 --set8 5F 00 --set8 48 04 --set8 2E 00 --set8 2F 00 --or8 1E 01
 * @sweep FFFC22 0 0 --set8 48 00 --set8 5E 00 --set8 5F 00 --set8 2E 00 --set8 2F 00 --set8 4A 00
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/set_anim(self, 0x18u);/set_anim(self, 0x1Au);/
 * @mutant s/if (health <= damage) {/if (health < damage) {/
 * @mutant s/+ 0x68u/+ 0x60u/
 * @mutant s/sor2_w16(self + OBJ_50, 0x1Eu);/sor2_w16(self + OBJ_50, 0x1Fu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_enemy_knocked_down(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x00E964u, call, "sor2_enemy_knocked_down", 2u)
