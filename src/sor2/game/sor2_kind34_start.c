/*
 * SoR2 native game logic: enemy kind $22 (table $01751C; M2.2c, Stage 3
 * on), state $14: its set-up by level and how it starts.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,       /* word */
    OBJ_POS_Y = 0x06u,       /* long: the sprite's Y */
    OBJ_ANIM = 0x0Eu,        /* word; bit 0: faces left */
    OBJ_X = 0x20u,           /* long */
    OBJ_Y = 0x24u,           /* long */
    OBJ_SPEED_X = 0x2Au,     /* long */
    OBJ_SPEED_Z = 0x2Eu,     /* long */
    OBJ_FLAGS_49 = 0x49u,    /* byte: bit 7 can be hit */
    OBJ_HEIGHT = 0x5Eu,      /* long: the height, its whole part the high word */
    OBJ_THROWN = 0xAAu,      /* long */
    OBJ_MOVE = 0xCEu,        /* word: here, how it starts (its low byte) */
    OBJ_MOVE_D0 = 0xD0u,     /* word */
    OBJ_FLAGS_DE = 0xDEu,    /* byte */
    OBJ_LEVEL = 0xDFu,       /* byte: the level, 0 to 6 */
    OBJ_PARAMS = 0xE0u,      /* 32 bytes: the level's odds and ranges */
    PARAMS = 0x017610u,      /* 7 records of 32 bytes */
    PALETTE_A = 0x0177F8u,   /* palette records ($001808) */
    PALETTE_B = 0x01781Au,
    PALETTE_C = 0x0177D6u,
    RAISED = 0xFF000000u,    /* -$100 in a long's high word */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* Raised $100: the height +$5E and the sprite's Y +$06 (high words). */
static void raise(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, RAISED);
    sor2_w32(self + OBJ_POS_Y, sor2_r32(self + OBJ_POS_Y) + RAISED);
}

/* @inside $01759C (its branch to $01845A, the handler of state $3C,
 * which no route runs from the dispatcher): speeds +$2A, +$AA and +$2E
 * cleared, animation $20, state $3E. */
static void hang(uint32_t self) {
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_THROWN, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
    set_anim(self, 0x20u);
    sor2_w16(self + OBJ_STATE, 0x3Eu);
}

/*
 * @routine $01759C
 *
 * Kind $22's set-up: +$DE bit 3 set; the 32 bytes of its level's record
 * (level +$DF, at most 6) at PARAMS copied to +$E0; +$CE read and
 * cleared. By its low byte: 1, palette A, +$DE bits 3 and 2 set, +$49
 * bit 7 cleared, state $16 and its wait ($017BAC) at once; 2, +$DE bits
 * 3 and 2 set, +$49 bit 7 cleared, state $32 at X $760, Y $CE raised
 * $100, palette B, +$CE 1, +$D0 $3C and the wait for a target ($01830E)
 * at once; 3, +$49 bit 7 cleared, state $3C raised $100, palette C, then
 * state $3E ($01845A); any other, palette A, +$DE bit 0 cleared and bit
 * 2 set, state 2 and its walk ($01783C) at once. Each animation is 0
 * (facing kept) before. The dispatcher reads no register it leaves.
 */
void sor2_kind34_start_state(uint32_t self) {
    set8(self + OBJ_FLAGS_DE, 0x08u);
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 6u) level = 6u;
    const uint8_t *params = sor2_data(PARAMS + (uint32_t)level * 32u, 32u);
    for (uint32_t i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS + i, params[i]);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    switch (how) {
    case 1u:
        sor2_load_palette(PALETTE_A);
        set8(self + OBJ_FLAGS_DE, 0x08u | 0x04u);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x16u);
        set_anim(self, 0x00u);
        sor2_kind22_wait_to_wake(self);
        return;
    case 2u:
        set8(self + OBJ_FLAGS_DE, 0x08u | 0x04u);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x32u);
        set_anim(self, 0x00u);
        sor2_w32(self + OBJ_X, 0x07600000u);
        sor2_w32(self + OBJ_Y, 0x00CE0000u);
        raise(self);
        sor2_load_palette(PALETTE_B);
        sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
        sor2_w16(self + OBJ_MOVE_D0, 0x3Cu);
        sor2_kind22_wake_state(self);
        return;
    case 3u:
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x3Cu);
        set_anim(self, 0x00u);
        raise(self);
        sor2_load_palette(PALETTE_C);
        hang(self);
        return;
    default:
        sor2_load_palette(PALETTE_A);
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        set8(self + OBJ_FLAGS_DE, 0x04u);
        sor2_w16(self + OBJ_STATE, 0x02u);
        set_anim(self, 0x00u);
        sor2_kind34_walk_about_state(self);
        return;
    }
}
