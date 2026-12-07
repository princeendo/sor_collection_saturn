/*
 * Enemy kind $26 (state table $012948, M2.2c): its attack state. The
 * enemy dispatcher's tail $00DD9E calls it through the table (JSR (A0))
 * with the enemy in A2 and its D3.B; it reads no register or flag the
 * handler leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_FRAME_TIME = 0x16u, /* word */
    OBJ_CE = 0xCEu,         /* word: nonzero when the attack starts */
    OBJ_LEVEL = 0xDFu,      /* byte */
};

/*
 * @routine $013400
 *
 * Kind $26's attack (`d3`: the dispatcher's D3.B, for $004FB2). When +$CE
 * is set its first byte is cleared and +$16 = $12 - 2 * (+$DF, at most
 * 7). Then the common attack state ($00F03A, jumped to).
 */
void sor2_kind38_attack(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_CE) != 0u) {
        sor2_w8(self + OBJ_CE, 0u);
        uint8_t level = sor2_r8(self + OBJ_LEVEL);
        if (level > 7u) level = 7u;
        sor2_w16(self + OBJ_FRAME_TIME, (uint16_t)(0x12u - 2u * level));
    }
    sor2_enemy_attack(self, d3);
}
