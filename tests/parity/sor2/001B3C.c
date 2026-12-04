/*
 * $001B3C sor2_draw_score: the player in A2. Its callers read no register
 * or flag it leaves; work RAM and the VDP writes are compared.
 *
 * @every 470
 * @sweep 97 0 255 --set8 96 00 --set8 97 00 --set8 98 00 --set8 99 01 --max 8
 * @sweep 96 0 65535 --step 3 --set8 96 00 --set8 97 00 --set8 99 01 --max 2
 * @sweep 74 -4 4 --set8 99 FF --max 32
 * @mutant s/if (digit != 0u || i == 5u) leading = false;/if (digit != 0u) leading = false;/
 * @mutant s/+ 0x000C0000u/+ 0x000A0000u/
 * @mutant s/TILE_BLANK = 0x3Bu/TILE_BLANK = 0x30u/
 * @mutant s/sor2_w8(self + OBJ_SCORE_DIRTY, 0u);//
 * @mutant s/(uint8_t)(b >> 4)/(uint8_t)(b \& 0x0Fu)/
 * @mutant s/if (sor2_r8(self + OBJ_SCORE_DIRTY) == 0u) return;//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_score(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x001B3Cu, call, "sor2_draw_score", 2u)
