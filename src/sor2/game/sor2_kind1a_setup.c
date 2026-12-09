/*
 * Kind $1A enemies (state table $0184D2, Stage 2 on): their first state,
 * which loads the level's parameters and picks how they start (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_Y = 0x06u,        /* long: the screen Y */
    OBJ_FLAGS_0A = 0x0Au, /* byte */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_HEIGHT = 0x5Eu,   /* long */
    OBJ_START = 0xCEu,    /* word: how it starts (its low byte) */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    OBJ_LEVEL = 0xDFu,    /* byte: the parameters' level, at most 10 */
    OBJ_PARAMS = 0xE0u,   /* 32 bytes */
    PARAMS = 0x01857Cu,   /* 32 bytes a level */
    HIGH_UP = 0xFF000000u, /* the height of one that drops in */
};

static void set_state(uint32_t self, uint16_t state, uint16_t anim) {
    sor2_w16(self + OBJ_STATE, state);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

static void clear_de0(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
}

/* High up, out of sight: height and screen Y - 256, +$0A bit 7 set. */
static void drop_in(uint32_t self, uint16_t state) {
    sor2_w32(self + OBJ_HEIGHT, HIGH_UP);
    sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + HIGH_UP);
    sor2_w8(self + OBJ_FLAGS_0A, (uint8_t)(sor2_r8(self + OBJ_FLAGS_0A) | 0x80u));
    set_state(self, state, 0x0008u);
}

/*
 * @inside $018BCE (its tail $018BF4, which $01851E jumps into)
 *
 * Kind $1A starts its lunge: it faces the player it goes for ($00F234;
 * bit 0 of D1, which is $0F when no player is in play), bit 0 of +$DE
 * and bit 7 of +$0A cleared, state $1E, animation $1C, +$2A and +$2E
 * cleared. It returns the D3.B $00F234 leaves (sor2_target_d3).
 */
static uint8_t lunge_start(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t face = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    clear_de0(self);
    sor2_w8(self + OBJ_FLAGS_0A, (uint8_t)(sor2_r8(self + OBJ_FLAGS_0A) & ~0x80u));
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(face | 0x1Cu));
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_SPEED_2E, 0u);
    return sor2_target_d3(t);
}

/*
 * @routine $01851E
 *
 * Kind $1A's state $16: the 32 bytes of parameters for the level +$DF
 * (at most 10) from $01857C to +$E0; then by the low byte of +$CE
 * (cleared): 1, bit 0 of +$DE cleared, state $22 (animation 8) and its
 * wait ($00E63E); 2, high up ($FF000000 to the height +$5E and added to
 * Y +$06, +$0A bit 7 set), state $24 (animation 8) and the lunge check
 * ($018BCE); 3, high up likewise, state $26 (animation 8) and the lunge's
 * start (the code at $018BF4); else bit 0 of +$DE cleared, state 2
 * (animation 0) and its walk ($018752). It returns the D3.B the state it
 * runs leaves (`d3` for the walk, which leaves +$DE bit 4 clear, so the
 * area move replaces it).
 */
uint8_t sor2_kind1a_setup_state(uint32_t self, uint8_t d3) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 10u) level = 10u;
    const uint8_t *p = sor2_data(PARAMS + (uint32_t)level * 32u, 32u);
    for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS + i, p[i]);
    const uint8_t start = sor2_r8(self + OBJ_START + 1u);
    sor2_w16(self + OBJ_START, 0u);
    switch (start) {
    case 1u:
        clear_de0(self);
        set_state(self, 0x0022u, 0x0008u);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 2u:
        drop_in(self, 0x0024u);
        return sor2_kind1a_lunge_check(self);
    case 3u:
        drop_in(self, 0x0026u);
        return lunge_start(self);
    default:
        clear_de0(self);
        set_state(self, 0x0002u, 0x0000u);
        sor2_kind1a_walk_state(self);
        return d3;
    }
}
