/*
 * $01759C sor2_kind34_start_state: the enemy in A2. The dispatcher reads
 * no register it leaves. The route starts each one with +$CE 0 or 1;
 * the sweeps set its low byte to 1, 2, 3 and 4 and the level to 7.
 *
 * @from 41600
 * @every 1
 * @sweep FFFC22 0 0 --set8 CF 01
 * @sweep FFFC22 0 0 --set8 CF 02
 * @sweep FFFC22 0 0 --set8 CF 03
 * @sweep FFFC22 0 0 --set8 CF 04 --set8 CE 01
 * @sweep FFFC22 0 0 --set8 DF 07
 * @mutant s/if (level > 6u) level = 6u;/if (level > 7u) level = 7u;/
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level * 16u/
 * @mutant s/(uint8_t)sor2_r16(self + OBJ_MOVE)/(uint8_t)(sor2_r16(self + OBJ_MOVE) >> 8)/
 * @mutant s/sor2_w32(self + OBJ_X, 0x07600000u)/sor2_w32(self + OBJ_X, 0x07700000u)/
 * @mutant s/OBJ_MOVE_D0, 0x3Cu)/OBJ_MOVE_D0, 0x3Du)/
 * @mutant s/sor2_load_palette(PALETTE_B)/sor2_load_palette(PALETTE_A)/
 * @mutant s/sor2_load_palette(PALETTE_C)/sor2_load_palette(PALETTE_A)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x3Eu)/sor2_w16(self + OBJ_STATE, 0x3Cu)/
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x16u)/sor2_w16(self + OBJ_STATE, 0x18u)/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x04u)/set8(self + OBJ_FLAGS_DE, 0x02u)/
 * @mutant s/clr8(self + OBJ_FLAGS_DE, 0x01u)/clr8(self + OBJ_FLAGS_DE, 0x02u)/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, RAISED)/sor2_w32(self + OBJ_HEIGHT, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind34_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01759Cu, call, "sor2_kind34_start_state", 2u)
