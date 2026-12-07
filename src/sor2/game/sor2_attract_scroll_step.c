/*
 * SoR2 native game logic: one step of the scroll at $FF9000 in the
 * title and attract sequence (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    SCROLL_FLAG = 0xFFFFFC40u, /* byte: set each step */
    SAVED_A = 0xFFFFEBB0u,     /* word: $FF901E's word before the step */
    SAVED_B = 0xFFFFEBB2u,     /* word: $FF9022 */
    POS_901E = 0xFFFF901Eu,    /* long */
    POS_9000 = 0xFFFF9000u,    /* long; its word steps back by 8 */
    POS_9004 = 0xFFFF9004u,
    POS_9008 = 0xFFFF9008u,
    POS_900C = 0xFFFF900Cu,
    WORD_9016 = 0xFFFF9016u,   /* word: counts eights, modulo $20 */
    WORD_9022 = 0xFFFF9022u,
    VERSION = 0xA10001u,       /* bit 7: an export console */
    STEP_EXPORT = 0x3D00u,
    STEP_JAPAN = 0x4000u,
};

/*
 * @routine $023ABE
 *
 * $FFFC40 = 1; $FFEBB0 and $FFEBB2 save the words at $FF901E and
 * $FF9022; then the step, $3D00 on an export console (bit 7 of the
 * version register $A10001) or $4000, is added to the longs at $FF901E,
 * $FF9000, $FF9004, $FF9008 and $FF900C. When $FF9000's word reaches 8
 * (signed) it goes back by 8 and $FF9016 counts up, back by $20 when it
 * reaches $20 (signed). Its callers ($023D76, $023DBA) read no register
 * it leaves.
 */
void sor2_attract_scroll_step(void) {
    sor2_w8(SCROLL_FLAG, 1u);
    sor2_w16(SAVED_A, sor2_r16(POS_901E));
    sor2_w16(SAVED_B, sor2_r16(WORD_9022));
    const uint32_t step = (sor2_dev_read(VERSION, 1u) & 0x80u) != 0u ? STEP_EXPORT : STEP_JAPAN;
    sor2_w32(POS_901E, sor2_r32(POS_901E) + step);
    sor2_w32(POS_9000, sor2_r32(POS_9000) + step);
    sor2_w32(POS_9004, sor2_r32(POS_9004) + step);
    sor2_w32(POS_9008, sor2_r32(POS_9008) + step);
    sor2_w32(POS_900C, sor2_r32(POS_900C) + step);
    if ((int16_t)sor2_r16(POS_9000) < 8) return;
    sor2_w16(POS_9000, (uint16_t)(sor2_r16(POS_9000) - 8u));
    sor2_w16(WORD_9016, (uint16_t)(sor2_r16(WORD_9016) + 1u));
    if ((int16_t)sor2_r16(WORD_9016) < 0x20) return;
    sor2_w16(WORD_9016, (uint16_t)(sor2_r16(WORD_9016) - 0x20u));
}
