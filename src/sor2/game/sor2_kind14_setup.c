/*
 * Enemy kind $14 (table $01C110), its first state: the object takes its
 * settings and how it comes in, then runs that state at once (M2.2c,
 * Stage 2 on). $01CA04, the pair's entrance (state $42), is the shared
 * ending of the first state and its own table entry.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_Y = 0x06u,     /* long */
    OBJ_FLAGS_0A = 0x0Au,  /* byte */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (the byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,    /* byte; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_X = 0x20u,         /* long: the shadow position (its word: the screen X) */
    OBJ_Y = 0x24u,         /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_HIT = 0x49u,       /* byte */
    OBJ_SPEED_5E = 0x5Eu,  /* long */
    OBJ_TWIN = 0xC0u,      /* long: the twin object */
    OBJ_ANIM_C8 = 0xC8u,   /* word: the animation kept for the twin */
    OBJ_SPLIT = 0xCAu,     /* byte: nonzero until the pair splits */
    OBJ_ENTRY = 0xCBu,     /* byte: how the pair comes in */
    OBJ_SETUP = 0xCEu,     /* word: the spawn's setting; the byte +$CF bit 7 takes a knife */
    OBJ_COUNT_D2 = 0xD2u,  /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_LEVEL_DF = 0xDFu,  /* byte: the settings row, up to 9 */
    OBJ_SETTINGS = 0xE0u,  /* 32 bytes from the row at $01C1A0 */
    OBJ_SPEED_FF = 0xFFu,  /* byte: the speed (<< 12, a long) */
    CAMERA_X = 0xFFFFFC22u, /* word */
    PLAYERS = 0xFFFFFC6Au,  /* word: twice the players' count */
    SETTINGS = 0x01C1A0u,   /* 10 rows of 32 bytes */
    SPEEDS = 0x01C2E0u,     /* bytes by $FFFC6A / 2 */
    SOUND_SPLIT = 0x0214u,
};

static void clr8(uint32_t at, uint8_t bits) { sor2_w8(at, (uint8_t)(sor2_r8(at) & ~bits)); }
static void set8(uint32_t at, uint8_t bits) { sor2_w8(at, (uint8_t)(sor2_r8(at) | bits)); }

/* +$0E keeps its facing (bit 0) and takes `anim`. */
static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/* The speed +$FF as a long: the byte << 12. */
static uint32_t own_speed(uint32_t self) { return (uint32_t)sor2_r8(self + OBJ_SPEED_FF) << 12; }

/* The X an entrance starts at: -$FFFC22 as a word, sign-extended and
 * swapped (EXT.L; SWAP: the low word is $FFFF when it is negative), plus
 * `offset`. */
static uint32_t entry_x(uint32_t offset) {
    const uint32_t v = (uint32_t)(int32_t)(int16_t)(uint16_t)(0u - sor2_r16(CAMERA_X));
    return ((v >> 16) | (v << 16)) + offset;
}

/*
 * @inside $01C2EA, its shared ending $01CA04 (also kind $14's state $42).
 *
 * The pair's entrance: a free enemy object ($00E3B4; none: self is
 * removed, $01D1D0) becomes self's twin ($01CB44): its +$1E bit 4 and
 * +$49 bit 7 cleared, the two linked both ways by +$C0. Self faces the
 * player it picks ($00F234: bit 0 of its D1, 1 with none), +$C8 keeps
 * the animation, +$1E bit 4 is set, the X speed is +$FF << 12. Then by
 * +$CB: 2 crosses (state $36, animation $30, $01CCEE), 3 throws off
 * (state $38, animation $36, $01CD88), 4 and 5 drop in from the left
 * (X -$FFFC22 - $50, facing left, X speed +$FF << 12) or the right
 * (+$190, facing right, the speed negated) with height $FFA00000, Z speed
 * $FFFC0000, state $3C, animation $32 and sound $0214 ($01CEE0); others
 * walk in (state $18, animation $30, $01CB80). The states after the pick
 * get its D3.B: |dY|, or $FF with no player. A2 stays self.
 */
void sor2_kind14_pair_entrance(uint32_t self) {
    const sor2_slot_t slot = sor2_take_any_enemy_slot();
    if (!slot.found) {
        (void)sor2_twin_remove(self, slot.obj);
        return;
    }
    const uint32_t twin = slot.obj;
    sor2_twin_copy(twin, self);
    clr8(twin + OBJ_FLAGS_1E, 0x10u);
    clr8(twin + OBJ_HIT, 0x80u);
    sor2_w32(self + OBJ_TWIN, twin);
    sor2_w32(twin + OBJ_TWIN, self);
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t left = t.found ? (uint16_t)(t.dirs & 0x01u) : 0x0001u;
    const uint8_t d3 = t.found ? (uint8_t)t.dy : 0xFFu;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | left));
    sor2_w16(self + OBJ_ANIM_C8, sor2_r16(self + OBJ_ANIM));
    set8(self + OBJ_FLAGS_1E, 0x10u);
    sor2_w32(self + OBJ_SPEED_X, own_speed(self));
    switch (sor2_r8(self + OBJ_ENTRY)) {
    case 2u:
        sor2_w16(self + OBJ_STATE, 0x0036u);
        set_anim(self, 0x0030u);
        sor2_kind14_cross(self, d3);
        return;
    case 3u:
        sor2_w16(self + OBJ_STATE, 0x0038u);
        set_anim(self, 0x0036u);
        sor2_kind14_throw_off(self, d3);
        return;
    case 4u:
        sor2_w32(self + OBJ_X, entry_x(0xFFB00000u));
        sor2_w32(self + OBJ_SPEED_X, own_speed(self));
        set8(self + OBJ_FACING, 0x01u);
        break;
    case 5u:
        sor2_w32(self + OBJ_X, entry_x(0x01900000u));
        sor2_w32(self + OBJ_SPEED_X, 0u - own_speed(self));
        clr8(self + OBJ_FACING, 0x01u);
        break;
    default:
        sor2_w16(self + OBJ_STATE, 0x0018u);
        set_anim(self, 0x0030u);
        sor2_kind14_walk_in(self);
        return;
    }
    sor2_w32(self + OBJ_SPEED_5E, 0xFFA00000u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFC0000u);
    sor2_w16(self + OBJ_STATE, 0x003Cu);
    set_anim(self, 0x0032u);
    sor2_sound_request(SOUND_SPLIT);
    sor2_kind14_drop_state(self, d3);
}

/* A state and an animation (the facing kept), then that state's handler
 * runs this frame. */
static void enter(uint32_t self, uint16_t state, uint16_t anim) {
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
}

/* +$CB, then state $42, animation $30, +$CA = $FF, +$1E bit 4 and the
 * entrance ($01C3B0). */
static void pair_in(uint32_t self, uint8_t entry) {
    sor2_w8(self + OBJ_ENTRY, entry);
    enter(self, 0x0042u, 0x0030u);
    sor2_w8(self + OBJ_SPLIT, 0xFFu);
    set8(self + OBJ_FLAGS_1E, 0x10u);
    sor2_kind14_pair_entrance(self);
}

/*
 * @routine $01C2EA
 *
 * Kind $14 state $14, the first: +$E0 to +$FF take the 32 bytes of row
 * +$DF (up to 9) at $01C1A0, then +$FF the byte at $01C2E0 + $FFFC6A / 2,
 * and +$CA is cleared. With the low nibble of +$CF 7: +$D2 = its high
 * nibble, +$CE cleared, +$49 bit 7 cleared, +$0A bit 7 set, Y +$06 +=
 * $100000, +$24 -= $500000, state $2E (rising, $01D276). Otherwise +$CF
 * bit 7 (cleared) takes a knife ($01C4EC), +$CE is cleared and +$CF picks
 * how it comes in: 1 to 6 the pair's entrance with +$CB 0 to 5 (4 takes a
 * pipe first, $01C566); 8 waits to wake (+$DE bit 0 cleared, state $20,
 * animation $20, $00E63E); 9 lurks (height and Y +$06 += $FFE80000, +$49
 * bit 7 cleared, state $22, animation $22, $01D4C2); $0A to $0C wait for
 * the last (+$49 bit 7 cleared, states $24 to $28, animations $1A, $1C,
 * $1E, $01D49A); 0 and the rest walk (+$DE bit 0 cleared, state 2,
 * $01C5CA). It returns the D3.B $01D276, $00E63E or $01D4C2 leaves,
 * else `d3`: the other states leave +$DE bit 4 clear, so the area move
 * replaces it.
 */
uint8_t sor2_kind14_setup_state(uint32_t self, uint8_t d3) {
    uint8_t row = sor2_r8(self + OBJ_LEVEL_DF);
    if (row > 9u) row = 9u;
    const uint8_t *settings = sor2_data(SETTINGS + (uint32_t)row * 32u, 32u);
    for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_SETTINGS + i, settings[i]);
    sor2_w8(self + OBJ_SPEED_FF, *sor2_data(SPEEDS + (sor2_r16(PLAYERS) >> 1), 1u));
    sor2_w8(self + OBJ_SPLIT, 0u);
    const uint16_t setup = sor2_r16(self + OBJ_SETUP);
    if ((setup & 0x000Fu) == 0x0007u) {
        sor2_w16(self + OBJ_SETUP, 0u);
        sor2_w16(self + OBJ_COUNT_D2, (uint16_t)((setup & 0x00F0u) >> 4));
        clr8(self + OBJ_HIT, 0x80u);
        set8(self + OBJ_FLAGS_0A, 0x80u);
        sor2_w32(self + OBJ_POS_Y, sor2_r32(self + OBJ_POS_Y) + 0x00100000u);
        sor2_w32(self + OBJ_Y, sor2_r32(self + OBJ_Y) - 0x00500000u);
        enter(self, 0x002Eu, 0x0000u);
        return sor2_twin_rise(self, d3);
    }
    const uint8_t cf = sor2_r8(self + OBJ_SETUP + 1u);
    sor2_w8(self + OBJ_SETUP + 1u, (uint8_t)(cf & 0x7Fu));
    if ((cf & 0x80u) != 0u) sor2_enemy_take_knife(self);
    const uint8_t how = (uint8_t)(sor2_r16(self + OBJ_SETUP) & 0x00FFu);
    sor2_w16(self + OBJ_SETUP, 0u);
    switch (how) {
    case 1u: pair_in(self, 0u); return d3;
    case 2u: pair_in(self, 1u); return d3;
    case 3u: pair_in(self, 2u); return d3;
    case 4u:
        sor2_enemy_take_pipe(self);
        pair_in(self, 3u);
        return d3;
    case 5u: pair_in(self, 4u); return d3;
    case 6u: pair_in(self, 5u); return d3;
    case 8u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x0020u, 0x0020u);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 9u:
        sor2_w32(self + OBJ_SPEED_5E, 0xFFE80000u);
        sor2_w32(self + OBJ_POS_Y, sor2_r32(self + OBJ_POS_Y) + 0xFFE80000u);
        clr8(self + OBJ_HIT, 0x80u);
        enter(self, 0x0022u, 0x0022u);
        return sor2_kind20_lurk(self, d3);
    case 0x0Au:
    case 0x0Bu:
    case 0x0Cu:
        clr8(self + OBJ_HIT, 0x80u);
        enter(self, (uint16_t)(0x0024u + (how - 0x0Au) * 2u), (uint16_t)(0x001Au + (how - 0x0Au) * 2u));
        sor2_twin_wait_last(self);
        return d3;
    default:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        enter(self, 0x0002u, 0x0000u);
        sor2_kind14_walk_state(self);
        return d3;
    }
}
