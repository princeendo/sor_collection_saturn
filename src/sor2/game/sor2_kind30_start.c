/*
 * SoR2 native game logic: enemy kind $1E (table $01907E; M2.2c, Stage 5
 * on) entering play: its level's record and how it starts.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_Y = 0x06u,         /* long */
    OBJ_0A = 0x0Au,        /* word; bit 15 (bit 7 of its first byte) */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_START = 0xCEu,     /* word: how it starts (its low byte), then the move kind */
    OBJ_FLAGS_DE = 0xDEu,  /* byte: bit 0 */
    OBJ_LEVEL = 0xDFu,     /* byte: its level, 0 to $0A */
    OBJ_RECORD = 0xE0u,    /* $20 bytes: the level's record */
    RECORDS = 0x019134u,   /* $20 bytes a level */
    RECORD_SIZE = 0x20u,
    LEVEL_LAST = 0x0Au,
    HIGH_UP = 0xFF000000u, /* height -$100 */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }

/* $0192B2, $0192DE: high above its place (height -$100, Y less $100),
 * bit 15 of +$0A set, `state`, animation $1A. */
static void drop_in(uint32_t self, uint16_t state) {
    sor2_w32(self + OBJ_HEIGHT, HIGH_UP);
    sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) + HIGH_UP);
    set8(self + OBJ_0A, 0x80u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, 0x1Au);
}

/* @inside $01994A, the ending of $019924 (sor2_kind30_lurk keeps its own
 * copy): it wakes. +$DE bit 0 and bit 15 of +$0A cleared, state $2C,
 * animation $1E, X and Y speeds 0. */
static void wake(uint32_t self) {
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_0A, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    set_anim(self, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
}

/*
 * @routine $0190D6
 *
 * Kind $1E's first state: the record of its level +$DF (at most $0A) at
 * $019134 + level * $20 is copied to +$E0-+$FF, and +$CE is cleared. By
 * the low byte +$CE had: 1 it waits to wake (+$DE bit 0 cleared, state
 * $26, animation $1A, $00E63E); 2 it drops in and lurks (state $28,
 * $019924); 3 it drops in and wakes at once (state $2A, $01994A); any
 * other it stands (+$DE bit 0 cleared, state 2, animation 0) and walks
 * ($01930A).
 *
 * It returns the D3.B it leaves: what $00E63E (1) or $019924 (2) leaves;
 * 3 keeps `d3`; any other `d3`: $01930A can write D3 but sets no +$DE
 * bit 4, so the area move overwrites it (not modelled).
 */
uint8_t sor2_kind30_start_state_d3(uint32_t self, uint8_t d3) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > LEVEL_LAST) level = LEVEL_LAST;
    const uint8_t *rec = sor2_data(RECORDS + (uint32_t)level * RECORD_SIZE, RECORD_SIZE);
    for (unsigned i = 0; i < RECORD_SIZE; i++) sor2_w8(self + OBJ_RECORD + i, rec[i]);
    const uint8_t start = (uint8_t)sor2_r16(self + OBJ_START);
    sor2_w16(self + OBJ_START, 0u);
    switch (start) {
    case 1u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x26u);
        set_anim(self, 0x1Au);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 2u:
        drop_in(self, 0x28u);
        return sor2_kind30_lurk_d3(self, d3);
    case 3u:
        drop_in(self, 0x2Au);
        wake(self);
        return d3;
    default:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x02u);
        set_anim(self, 0x00u);
        sor2_kind1e_walk_state(self);
        return d3;
    }
}
