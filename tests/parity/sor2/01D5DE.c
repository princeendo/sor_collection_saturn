/*
 * $01D5DE sor2_kind2c_start_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01D58E), which reads no register it leaves.
 * No route starts kind $2C with +$CE 1 to 3: the first sweep sets each
 * (and 4); the second steps the level +$DF from 0 to $0C; the last two
 * lurk (+$CE 2) at screen X ($FFFC22 + X) from below $10 up, and with
 * player 1 at X $0100 (player 2 far off) and self around it.
 *
 * @from 110200
 * @every 1
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00
 * @sweep DE 0 12 --set8 DF 00
 * @sweep 20 -32 32 --step 4 --max 4 --set8 20 00 --set8 21 40 --set8 FFFC22 FF --set8 FFFC23 D0 --set8 CE 00 --set8 CF 02
 * @sweep 20 -128 128 --step 8 --max 4 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 07 --set8 FFF021 00 --set8 DC 00 --set8 DD 00 --set8 20 01 --set8 21 00 --set8 FFFC22 FF --set8 FFFC23 A0 --set8 CE 00 --set8 CF 02
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level << 4/
 * @mutant s/OBJ_LEVEL) > 0x0Au ? 0x0Au/OBJ_LEVEL) > 0x0Au ? 0x09u/
 * @mutant s/^    case 1u:/    case 4u:/
 * @mutant s/OBJ_STATE, 0x16u/OBJ_STATE, 0x18u/
 * @mutant s/hide_above(self, 0x24u)/hide_above(self, 0x22u)/
 * @mutant s/OBJ_HEIGHT, 0xFF000000u/OBJ_HEIGHT, 0xFE000000u/
 * @mutant s/OBJ_TILE) | 0x80u/OBJ_TILE) | 0x40u/
 * @mutant s/if (x < 0x10) {/if (x < 0x20) {/
 * @mutant s/t.dx <= 0x50u/t.dx <= 0x40u/
 * @mutant s/OBJ_STATE, 0x28u/OBJ_STATE, 0x2Au/
 * @mutant s/set_anim(self, 6u)/set_anim(self, 4u)/
 * @mutant s/OBJ_STATE, 2u);/OBJ_STATE, 4u);/
 * @mutant s/sor2_kind2c_walk_state(self);$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind2c_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01D5DEu, call, "sor2_kind2c_start_state", 2u)
