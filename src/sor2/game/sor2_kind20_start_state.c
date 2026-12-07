/*
 * SoR2 native game logic: enemy kind $20 (table $0199C0; M2.2c, Stage 2
 * on) coming into play, its state 0.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_0A = 0x0Au,        /* word: bits 13-14 the sprite's priority bits */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_1E = 0x1Eu,        /* byte */
    OBJ_X = 0x20u,         /* long: X, 16.16 */
    OBJ_Y = 0x24u,         /* long: Y, 16.16 */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be hit */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height, 16.16 */
    OBJ_LIFT = 0xC0u,      /* long */
    OBJ_C4 = 0xC4u,        /* byte */
    OBJ_MOVE = 0xCEu,      /* word: how it starts (0 to 2), then the move kind */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_LEVEL = 0xDFu,     /* byte: picks its record (0 to 9) */
    OBJ_RECORD = 0xE0u,    /* 32 bytes copied from its record */
    SCROLL_X = 0xFFFFFC22u, /* word */
    RECORDS = 0x019AA0u,   /* ten records of 32 bytes */
    RECORD_SIZE = 0x20u,
    LEVEL_MAX = 9u,
    PALETTE = 0x019CC6u,   /* its palette record ($001808) */
    SOUND_ENTER = 0x043Bu,
    SOUND_ENTER2 = 0x0001u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}
static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & (uint8_t)~bits)); }

/* $019BE0 and $019C3E's shared start: its palette, +$0A's bits 13-14 =
 * 1 and bit 15 set, +$DE bits 3 and 2 set, +$49 bit 7 cleared. */
static void enter_hidden(uint32_t self) {
    sor2_load_palette(PALETTE);
    sor2_w16(self + OBJ_0A, (uint16_t)((sor2_r16(self + OBJ_0A) & 0x9FFFu) | 0xA000u));
    or8(self + OBJ_FLAGS_DE, 0x08u);
    or8(self + OBJ_FLAGS_DE, 0x04u);
    clear8(self + OBJ_FLAGS_49, 0x80u);
}

/*
 * @routine $019A2C
 *
 * State 0 of kind $20 (table $0199C0): +$1E = $1C, +$DE bit 3 set, the
 * 32-byte record at $019AA0 + 32 * min(+$DF, 9) copied to +$E0, +$C0 and
 * +$C4 cleared, the height +$5E = -$20 (16.16). +$CE (then cleared) says
 * how it starts, by its low byte: 1 waits off the screen's left (state
 * $36, animation $34, X = -$FFFC22 - $40, X speed 6, Y $C0, height -$68,
 * facing left, sounds $043B and $0001, then the wait $01A904 this frame);
 * 2 comes up from below at X $4C0, Y $98 (state $34, height $90, Z speed
 * -$8000, then $01A8CC, which no route runs); any other walks about
 * (+$DE bit 0 cleared, state 2, animation 0, then $019CE8 this frame).
 * Both 1 and 2 load its palette ($019CC6) and hide it from hits. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind20_start_state(uint32_t self) {
    sor2_w8(self + OBJ_1E, 0x1Cu);
    or8(self + OBJ_FLAGS_DE, 0x08u);
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > LEVEL_MAX) level = LEVEL_MAX;
    const uint8_t *record = sor2_data(RECORDS + (uint32_t)level * RECORD_SIZE, RECORD_SIZE);
    for (uint32_t i = 0; i < RECORD_SIZE; i++) sor2_w8(self + OBJ_RECORD + i, record[i]);
    sor2_w32(self + OBJ_LIFT, 0u);
    sor2_w8(self + OBJ_C4, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFE00000u);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    if (how == 1u) {
        /* $019C3E */
        enter_hidden(self);
        sor2_w16(self + OBJ_STATE, 0x36u);
        set_anim(self, 0x34u);
        /* NEG.W, EXT.L, SWAP: the low word is the sign word of -$FFFC22. */
        const uint16_t x = (uint16_t)(0u - sor2_r16(SCROLL_X));
        const uint32_t fraction = (x & 0x8000u) != 0u ? 0xFFFFu : 0u;
        sor2_w32(self + OBJ_X, (((uint32_t)x << 16) | fraction) + 0xFFC00000u);
        sor2_w32(self + OBJ_SPEED_X, 0x00060000u);
        or8(self + OBJ_ANIM + 1u, 0x01u);
        sor2_w32(self + OBJ_Y, 0x00C00000u);
        sor2_w32(self + OBJ_HEIGHT, 0xFF980000u);
        sor2_sound_request(SOUND_ENTER);
        sor2_sound_request(SOUND_ENTER2);
        sor2_kind32_wait(self);
        return;
    }
    if (how == 2u) {
        /* $019BE0 */
        enter_hidden(self);
        sor2_w16(self + OBJ_STATE, 0x34u);
        set_anim(self, 0x00u);
        sor2_w32(self + OBJ_X, 0x04C00000u);
        sor2_w32(self + OBJ_Y, 0x00980000u);
        sor2_w32(self + OBJ_HEIGHT, 0x00900000u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFF8000u);
        sor2_outside_slice(0x01A8CCu);
        return;
    }
    /* $019A84 */
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    sor2_w16(self + OBJ_STATE, 2u);
    set_anim(self, 0x00u);
    sor2_kind20_walk_about_state(self);
}
