/*
 * A stage's swaying background: the next offset of its 16-step cycle
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    SWAY_STEP = 0xFFFFFC72u,  /* word: counts up each call */
    SWAY_OFFSET = 0xFFFFFC64u, /* word */
    SWAY_TABLE = 0x003576u,   /* 16 words: 0, -1, -2, -4, -6, -7 x4, -6, -4, -3, -2, 0 ... */
};

/*
 * @routine $00355E
 *
 * The offset at SWAY_TABLE + ((step $FFFC72 & $78) >> 2), a word: one
 * entry every eight steps, 16 in all. It goes to $FFFC64 and is returned
 * (D0.W), and the step goes up by 1. Its callers $003554 (which stores
 * D0.W at $FFFC1E) and $003596 read no other register it leaves.
 */
uint16_t sor2_stage_sway(void) {
    const uint16_t step = sor2_r16(SWAY_STEP);
    const uint16_t offset = sor2_be16(sor2_data(SWAY_TABLE + (uint32_t)((step & 0x78u) >> 2), 2u));
    sor2_w16(SWAY_OFFSET, offset);
    sor2_w16(SWAY_STEP, (uint16_t)(step + 1u));
    return offset;
}
