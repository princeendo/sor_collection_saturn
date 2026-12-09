/*
 * SoR2 native game logic: enemy kind $18 (table $016B6A; M2.2c, Stage 4
 * on), state $14: its set-up by level and how it starts.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_Y = 0x06u,     /* long: the sprite's Y */
    OBJ_0A = 0x0Au,        /* byte: bit 7 (bit 15 of the word) */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height, its whole part the high word */
    OBJ_CRY = 0xC0u,       /* word */
    OBJ_MOVE = 0xCEu,      /* word: here, how it starts (its low byte) */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_LEVEL = 0xDFu,     /* byte: the level, 0 to 9 */
    OBJ_PARAMS = 0xE0u,    /* 32 bytes: the level's odds and ranges */
    PARAMS = 0x016C20u,    /* 10 records of 32 bytes */
    RAISED = 0xFF000000u,  /* -$100 in a long's high word */
    SOUND_SPRING = 0x043Du,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* Raised $100 (the height +$5E and the sprite's Y +$06), +$0A bit 7
 * set, animation 4 and `state`. */
static void raise_hidden(uint32_t self, uint16_t state) {
    sor2_w32(self + OBJ_HEIGHT, RAISED);
    sor2_w32(self + OBJ_POS_Y, sor2_r32(self + OBJ_POS_Y) + RAISED);
    set8(self + OBJ_0A, 0x80u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, 0x04u);
}

/* @inside $016BBE (its branch to $017470, the handler of state $28 and
 * the end of $01744A, which sor2_kind24_lurk holds inline; no route runs
 * it from the dispatcher): kind $18 springs. It faces its target
 * ($00F234; bit 0 of D1, 1 with none), clears +$DE bit 0 and +$0A bit 7,
 * animation $30, state $2A, X and Y speeds 0, sound $043D. Returns the
 * D3.B $00F234 leaves (the sound request keeps D3). */
static uint8_t spring(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t right = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | right));
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_0A, 0x80u);
    set_anim(self, 0x30u);
    sor2_w16(self + OBJ_STATE, 0x2Au);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_sound_request(SOUND_SPRING);
    return sor2_target_d3(t);
}

/*
 * @routine $016BBE
 *
 * Kind $18's set-up: the 32 bytes of its level's record (level +$DF, at
 * most 9) at PARAMS copied to +$E0, +$C0 cleared, +$CE read and cleared.
 * By its low byte: 1, +$DE bit 0 cleared, animation 4, state $24 and the
 * wait ($00E63E) at once; 2, raised $100 out of sight (+$0A bit 7),
 * animation 4, state $26 and its lurk ($01744A) at once; 3, the same
 * with state $28, then it springs at once ($017470, inside $01744A); any
 * other, +$DE bit 0 cleared, animation 0, state 2 and its walk
 * ($016DD6) at once.
 *
 * It returns the D3.B it leaves: what $00E63E (1), $01744A (2) or the
 * spring's $00F234 (3) leaves; any other `d3`: $016DD6 can write D3 but
 * sets no +$DE bit 4, so the area move overwrites it (not modelled).
 */
uint8_t sor2_kind24_start_state_d3(uint32_t self, uint8_t d3) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 9u) level = 9u;
    const uint8_t *params = sor2_data(PARAMS + (uint32_t)level * 32u, 32u);
    for (uint32_t i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS + i, params[i]);
    sor2_w16(self + OBJ_CRY, 0u);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    switch (how) {
    case 1u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x24u);
        set_anim(self, 0x04u);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 2u:
        raise_hidden(self, 0x26u);
        return sor2_kind24_lurk_d3(self);
    case 3u:
        raise_hidden(self, 0x28u);
        return spring(self);
    default:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x02u);
        set_anim(self, 0x00u);
        sor2_kind18_walk_chain(self);
        return d3;
    }
}
