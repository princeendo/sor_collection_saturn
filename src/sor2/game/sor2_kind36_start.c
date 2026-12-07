/*
 * Enemy kind $24 (state table $011DB0, Stage 5 on, M2.2c): state $14,
 * entering play.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_Y = 0x06u,        /* long: the screen Y */
    OBJ_FLAGS_0A = 0x0Au, /* byte; bit 7 */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long: the height's speed */
    OBJ_FLAGS_49 = 0x49u, /* byte; bit 7: a candidate */
    OBJ_HEIGHT = 0x5Eu,   /* long; negative above the floor */
    OBJ_HOW = 0xCEu,      /* word: how it enters (its low byte read) */
    OBJ_FLAGS_DE = 0xDEu, /* byte; bits 0, 2, 3 */
    OBJ_LEVEL = 0xDFu,    /* byte: the level, 7 at most here */
    OBJ_TRAITS = 0xE0u,   /* 32 bytes copied from the level's record */
    TRAITS = 0x011E6Eu,   /* 8 records of 32 bytes */
    TRAITS_SIZE = 0x20u,
    PALETTE_A = 0x011FD6u, /* $001808 records */
    PALETTE_B = 0x011FF8u,
    HIGH = 0xFF000000u,    /* $FF00 pixels above */
};

static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @inside $0128BE
 *
 * Kind $24's state $28 (the code state $14 runs at once): +$DE bit 0 and
 * +$0A bit 7 cleared, state $2A with animation $3E, the speeds +$2A and
 * +$2E 0.
 */
static void drop_in(uint32_t self) {
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_FLAGS_0A, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x2Au);
    set_anim(self, 0x3Eu);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
}

/*
 * @routine $011E0C
 *
 * Kind $24's state $14 for `self` (A2): the 32 bytes of its level's
 * record (+$DF, 7 at most; $011E6E) to +$E0, +$CE cleared; then by the
 * low byte of the old +$CE:
 *  1: palette $011FD6 ($001808), +$DE bits 3 and 2 set, +$49 bit 7
 *     cleared, state $26 (animation 0) and that state's code at once
 *     ($01288A);
 *  2: palette $011FF8, $FF00 above the floor (+$5E, and +$06 raised as
 *     much), +$0A bit 7 set, state $28 and its code at once ($0128BE:
 *     state $2A, animation $3E, still);
 *  else: palette $011FF8, +$DE bit 0 cleared, state 2 (animation 0) and
 *     that state's code at once ($01201A).
 * The pass reads no register it leaves.
 */
void sor2_kind36_start_state(uint32_t self) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 7u) level = 7u;
    const uint8_t *traits = sor2_data(TRAITS + (uint32_t)level * TRAITS_SIZE, TRAITS_SIZE);
    for (uint32_t i = 0; i < TRAITS_SIZE; i++) sor2_w8(self + OBJ_TRAITS + i, traits[i]);
    const uint8_t how = sor2_r8(self + OBJ_HOW + 1u);
    sor2_w16(self + OBJ_HOW, 0u);
    switch (how) {
    case 1u:
        sor2_load_palette(PALETTE_A);
        or8(self + OBJ_FLAGS_DE, 0x08u);
        or8(self + OBJ_FLAGS_DE, 0x04u);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x26u);
        set_anim(self, 0x00u);
        sor2_kind36_wait_state(self);
        return;
    case 2u:
        sor2_load_palette(PALETTE_B);
        sor2_w32(self + OBJ_HEIGHT, HIGH);
        sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + HIGH);
        or8(self + OBJ_FLAGS_0A, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x28u);
        set_anim(self, 0x00u);
        drop_in(self);
        return;
    default:
        sor2_load_palette(PALETTE_B);
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 2u);
        set_anim(self, 0x00u);
        sor2_kind36_walk_state(self);
        return;
    }
}
