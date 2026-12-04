/*
 * Taking free object slots for enemies and effects, the players' "in play"
 * test, and the stage's object reset (M2.2b). Called by the enemy scripts
 * ($00DE94 and on).
 */
#include "sor2_game.h"

enum {
    PLAYER1 = 0xFFFFEF00u,   /* the two players' objects; +$00 is the state word */
    PLAYER2 = 0xFFFFF000u,
    PLAYER_STRIDE = 0x100u,
    STATE_IN_PLAY_END = 0x32u, /* states 1..$31: in play */
    ENEMY_FIRST = 0xFFFFF600u, /* enemy objects, taken from here down by $100 */
    ENEMY_SECOND = 0xFFFFF500u,
    ENEMY_LAST = 0xFFFFF100u,
    EFFECT_FIRST = 0xFFFFFA60u, /* thirteen effect slots of $20 bytes */
    EFFECT_STRIDE = 0x20u,
    EFFECT_COUNT = 13u,
    ITEM_FIRST = 0xFFFFF700u,   /* six item objects of $80 bytes */
    ITEM_STRIDE = 0x80u,
    ITEM_COUNT = 6u,
    CAMERA_X = 0xFFFFFC22u,     /* word */
    CAMERA_Y = 0xFFFFFC26u,     /* word */
    OBJ_STATE = 0x00u,          /* word: 0 is a free slot */
    OBJ_LINK = 0x10u,           /* word: $FFFF for none */
    OBJ_Y = 0x24u,              /* long, 16.16 */
};

static bool in_play(uint32_t player) {
    const uint16_t state = sor2_r16(player + OBJ_STATE);
    return state != 0u && state < STATE_IN_PLAY_END;
}

/*
 * @routine $00E610
 *
 * Is player 1 in play: its state word $FFEF00 nonzero and below $32 (the
 * original's C clear; C set otherwise). $00E624 tests player 2 at $FFF000
 * with the same ending. Its callers ($00DFA8, $00E41A, $00F28C and others)
 * read C alone.
 */
bool sor2_player1_in_play(void) { return in_play(PLAYER1); }

/*
 * @routine $00E624
 *
 * Is player 2 in play ($FFF000), as $00E610. Its callers ($00DFAE,
 * $00E420, $00F2BC and others) read C alone.
 */
bool sor2_player2_in_play(void) { return in_play(PLAYER2); }

/*
 * @inside $00E3DC, the shared ending of $00E3B4, $00E410 and $00E44C (reached by a
 * branch, never called): reset the taken object's link, speeds and flags.
 */
static void init_enemy(uint32_t obj) {
    sor2_w16(obj + OBJ_LINK, 0xFFFFu);
    sor2_w32(obj + 0x40u, 0u);
    sor2_w32(obj + 0x44u, 0u);
    sor2_w32(obj + 0x5Au, 0u);
    sor2_w32(obj + 0x5Eu, 0u);
    sor2_w8(obj + 0x1Eu, 0u);
    sor2_w8(obj + 0x49u, 0u);
    sor2_w8(obj + 0x48u, 0u);
    sor2_w8(obj + 0x32u, 0u);
    sor2_w8(obj + 0x1Fu, 0u);
    sor2_w8(obj + 0x9Bu, 0u);
}

/*
 * @routine $00E356
 *
 * Take the first free effect slot (state word 0) of the thirteen at
 * $FFFA60: its link +$10 becomes $FFFF and +$1F, +$1E 0. Returns it (A0,
 * C clear); with none free, not found and A0 past the last ($FFFC00),
 * which some callers ($015DCC, $01DC24) use without testing C. It restores
 * D2. Callers read C and A0.
 */
sor2_slot_t sor2_take_effect_slot(void) {
    uint32_t obj = EFFECT_FIRST;
    for (unsigned i = 0; i < EFFECT_COUNT; i++, obj += EFFECT_STRIDE) {
        if (sor2_r16(obj + OBJ_STATE) == 0u) {
            sor2_w16(obj + OBJ_LINK, 0xFFFFu);
            sor2_w8(obj + 0x1Fu, 0u);
            sor2_w8(obj + 0x1Eu, 0u);
            return (sor2_slot_t){true, obj};
        }
    }
    return (sor2_slot_t){false, obj};
}

/*
 * @routine $00E410
 *
 * Take a free enemy object: the first free (state word 0) of $FFF600 down
 * to $FFF100 by $100 when both players are in play ($00E610, $00E624),
 * else of $FFF500 down to $FFF100; then reset it ($00E3DC). Returns it
 * (A0, C clear), or not found with A0 = $FFF000. It restores D2. Its
 * caller ($00E08C) reads C and A0.
 */
sor2_slot_t sor2_take_enemy_slot(void) {
    uint32_t obj = ENEMY_FIRST;
    if (!sor2_player1_in_play() || !sor2_player2_in_play()) obj = ENEMY_SECOND;
    for (; obj >= ENEMY_LAST; obj -= PLAYER_STRIDE) {
        if (sor2_r16(obj + OBJ_STATE) == 0u) {
            init_enemy(obj);
            return (sor2_slot_t){true, obj};
        }
    }
    return (sor2_slot_t){false, obj};
}

/*
 * @routine $00E44C
 *
 * Take the enemy object $FFF100 when it is free (state word 0) and reset
 * it ($00E3DC): found (C clear); else not (C set). A0 is $FFF100 either
 * way. Its caller ($00E082) reads C and A0.
 */
sor2_slot_t sor2_take_last_enemy_slot(void) {
    if (sor2_r16(ENEMY_LAST + OBJ_STATE) != 0u) return (sor2_slot_t){false, ENEMY_LAST};
    init_enemy(ENEMY_LAST);
    return (sor2_slot_t){true, ENEMY_LAST};
}

/*
 * @routine $00E5CA
 *
 * A new enemy's position from its script: `x` (D0) and `y` (D1) are 16.16
 * longs (the script's words in the high halves). A zero `y` becomes player
 * 1's +$24 when player 1 is in play, else player 2's when player 2 is,
 * else ($FFFC26 + $C0) << 16. Then the camera X $FFFC22 is taken from x's
 * high word. Its caller ($00E06E) reads D0 and D1 (and not A1, which the
 * original leaves at the player it looked at).
 */
sor2_pos_t sor2_spawn_position(uint32_t x, uint32_t y) {
    if (y == 0u) {
        if (in_play(PLAYER1)) {
            y = sor2_r32(PLAYER1 + OBJ_Y);
        } else if (in_play(PLAYER2)) {
            y = sor2_r32(PLAYER2 + OBJ_Y);
        } else {
            y = (uint32_t)(uint16_t)(sor2_r16(CAMERA_Y) + 0xC0u) << 16;
        }
    }
    x = (uint32_t)(uint16_t)((x >> 16) - sor2_r16(CAMERA_X)) << 16 | (x & 0xFFFFu);
    return (sor2_pos_t){x, y};
}

/*
 * @routine $010A4E
 *
 * Reset the stage's objects: the six item objects at $FFF700 ($80 bytes
 * each) to an empty kind-$3C object, bit 0 of +$32 cleared in the eight
 * objects from $FFEF00 ($100 bytes each), and the thirteen effect slots at
 * $FFFA60 freed. Its caller ($00DEAC, in the script loop) reads none of
 * the registers it leaves.
 */
void sor2_reset_objects(void) {
    uint32_t obj = ITEM_FIRST;
    for (unsigned i = 0; i < ITEM_COUNT; i++, obj += ITEM_STRIDE) {
        sor2_w16(obj + 0x0Cu, 0x003Cu);
        sor2_w16(obj + 0x0Au, 0x03C7u);
        sor2_w8(obj + 0x1Eu, 0u);
        sor2_w16(obj + 0x0Eu, 0u);
        sor2_w16(obj + OBJ_STATE, 0u);
        sor2_w16(obj + OBJ_LINK, 0xFFFFu);
        sor2_w8(obj + 0x48u, 0u);
        sor2_w8(obj + 0x49u, 0u);
        sor2_w8(obj + 0x1Fu, 0u);
        sor2_w8(obj + 0x32u, 0x80u);
        sor2_w16(obj + 0x72u, 3u);
        sor2_w16(obj + 0x28u, 0x18u);
        sor2_w16(obj + 0x66u, 8u);
        sor2_w16(obj + 0x68u, 8u);
        sor2_w16(obj + 0x6Au, 8u);
        sor2_w32(obj + 0x5Au, 0u);
        sor2_w32(obj + 0x5Eu, 0u);
        sor2_w32(obj + 0x40u, 0u);
        sor2_w32(obj + 0x44u, 0u);
    }
    obj = PLAYER1;
    for (unsigned i = 0; i < 8u; i++, obj += PLAYER_STRIDE) {
        sor2_w8(obj + 0x32u, (uint8_t)(sor2_r8(obj + 0x32u) & 0xFEu));
    }
    obj = EFFECT_FIRST;
    for (unsigned i = 0; i < EFFECT_COUNT; i++, obj += EFFECT_STRIDE) {
        sor2_w16(obj + OBJ_STATE, 0u);
        sor2_w8(obj + 0x1Eu, 0u);
        sor2_w16(obj + OBJ_LINK, 0xFFFFu);
    }
}
