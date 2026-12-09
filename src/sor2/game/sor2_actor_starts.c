/*
 * SoR2 native game logic: the first frames of enemy kinds $0E (Barbon) and
 * $12 (Signal) (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_6 = 0x06u,     /* long */
    OBJ_TAG = 0x0Au,       /* byte: bit 7 set */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 faces left */
    OBJ_X = 0x20u,         /* word: X in the stage */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_OFFSET_Y = 0x5Eu,  /* long */
    OBJ_MOVE = 0xCEu,      /* word: how it starts (cleared) */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_LEVEL = 0xDFu,     /* byte: the odds record */
    OBJ_ODDS = 0xE0u,      /* 32 bytes */
    ODDS_SIZE = 32u,
    CAMERA_X = 0xFFFFFC22u, /* word: added to an object's X for its screen X */
    WAKE_RANGE_X = 0x40u,   /* |dX| up to this wakes it */
};

static const int16_t WAKE_SCREEN_X = 0x40; /* screen X left of which a waiting enemy wakes */

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}
static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The odds record min(+$DF, last) of `records` to +$E0; returns +$CE's low
 * byte and clears +$CE. */
static uint8_t take_odds(uint32_t self, uint32_t records, uint8_t last) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > last) level = last;
    const uint8_t *odds = sor2_data(records + (uint32_t)level * ODDS_SIZE, ODDS_SIZE);
    for (uint32_t i = 0u; i < ODDS_SIZE; i++) sor2_w8(self + OBJ_ODDS + i, odds[i]);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    return how;
}

static void enter(uint32_t self, uint16_t state, uint16_t anim) {
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
}

/*
 * @routine $01639C
 *
 * State $14 of kind $12, Signal (table $016350), his first frame: the 32
 * bytes of odds record min(+$DF, $0A) at $0163F6 go to +$E0, and +$CE
 * (cleared) says how he starts: 1 waits to wake (state $24, then
 * $00E63E); 2 waits to drop in (bit 7 of +$49 cleared, state $16,
 * animation 6, then $016958); 3 lurks (state $26, animation 2, then
 * $016B20); any other stands (state 2). 1, 3 and the others clear bit 0 of +$DE.
 *
 * It returns the D3.B it leaves: what $00E63E (1) or $016B20 (3) leaves,
 * otherwise `d3`. $016958 (2) can leave $00F234's but sets no +$DE bit 4,
 * so the area move overwrites it: not modelled (`d3`).
 */
uint8_t sor2_signal_start_d3(uint32_t self, uint8_t d3) {
    switch (take_odds(self, 0x0163F6u, 0x0Au)) {
    case 1u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x24u, 0x00u);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 2u:
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_MOVE, 0u);
        enter(self, 0x16u, 0x06u);
        sor2_signal_wait(self);
        return d3;
    case 3u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x26u, 0x02u);
        return sor2_signal_lurk_d3(self, d3);
    default:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x02u, 0x00u);
        return d3;
    }
}

/*
 * @routine $014E16
 *
 * State $14 of kind $0E, Barbon (table $014DB2), his first frame: the 32
 * bytes of odds record min(+$DF, 5) at $014E82 go to +$E0, and +$CE
 * (cleared) says how he starts, each with a palette ($001808): 0 does
 * nothing (palette $014FF2, state $22, animation $20, then $01543A); 1
 * waits at the bar (palette $014FF2, bits 3 and 2 of +$DE set, bit 7 of
 * +$49 cleared, state $2C, animation $1A, then $015458); 3 waits to wake
 * (palette $015014, state $2E, then $00E63E); 4 (palette $015036, +$5E =
 * $FF000000, +$06 plus $FF000000, bit 7 of +$0A set, state $30) drops
 * in ($015882); 2 and any other stand (palette $015014, state 2). 3 and the others clear bit 0 of
 * +$DE.
 *
 * It returns the D3.B it leaves: what $00E63E (3) leaves, otherwise `d3`
 * (the palette load $001808 keeps D3). $015458 (1) can leave $00F234's
 * but sets no +$DE bit 4, so the area move overwrites it: not modelled.
 */
uint8_t sor2_barbon_start_d3(uint32_t self, uint8_t d3) {
    switch (take_odds(self, 0x014E82u, 5u)) {
    case 0u:
        sor2_load_palette(0x014FF2u);
        enter(self, 0x22u, 0x20u);
        sor2_barbon_idle(self);
        return d3;
    case 1u:
        sor2_load_palette(0x014FF2u);
        set8(self + OBJ_FLAGS_DE, 0x08u);
        set8(self + OBJ_FLAGS_DE, 0x04u);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        enter(self, 0x2Cu, 0x1Au);
        sor2_barbon_wait(self);
        return d3;
    case 3u:
        sor2_load_palette(0x015014u);
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x2Eu, 0x00u);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 4u:
        sor2_load_palette(0x015036u);
        sor2_w32(self + OBJ_OFFSET_Y, 0xFF000000u);
        sor2_w32(self + OBJ_POS_6, sor2_r32(self + OBJ_POS_6) + 0xFF000000u);
        set8(self + OBJ_TAG, 0x80u);
        enter(self, 0x30u, 0x00u);
        sor2_barbon_drop(self);
        return d3;
    default:
        sor2_load_palette(0x015014u);
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x02u, 0x00u);
        return d3;
    }
}

/*
 * @routine $016B20
 *
 * State $26 of kind $12, Signal (table $016350; $01639C with +$CE 3 sets
 * it): after the hit and held reactions ($00541A, $00552C; either taken
 * ends the frame) he lurks, facing left (bit 0 of +$0F) and never moving
 * by his speeds (bit 4 of +$DE), until left of screen X $40 or a target
 * ($00F234) is within $40 across; then +$CE is cleared, +$D0 becomes $14
 * and he goes to state 2.
 *
 * It returns the D3.B it leaves: what $00F234 leaves when it ran
 * (sor2_target_d3), otherwise `d3` (the reactions keep D3).
 */
uint8_t sor2_signal_lurk_d3(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return d3;
    if (sor2_hold_reaction(self)) return d3;
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (x >= WAKE_SCREEN_X) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > WAKE_RANGE_X) {
            set8(self + OBJ_FLAGS_DE, 0x10u);
            set8(self + OBJ_FACING, 0x01u);
            return d3;
        }
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0x14u);
    sor2_w16(self + OBJ_STATE, 2u);
    return d3;
}

/*
 * @routine $015882
 *
 * State $30 of kind $0E, Barbon (table $014DB2; $014E16 with +$CE 4 sets
 * it): he drops in, bit 0 of +$DE and bit 7 of +$0A cleared, state $32
 * with animation $1E and no speeds. The dispatcher reads no register it
 * leaves.
 */
void sor2_barbon_drop(uint32_t self) {
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_TAG, 0x80u);
    enter(self, 0x32u, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
}
