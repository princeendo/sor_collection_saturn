/*
 * The players walk out at a stage's end (M2.2c): the pad bits the walk
 * gives each player, and the effect objects started when the first one
 * reaches the right edge.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_X = 0x20u,        /* word: the shadow X */
    OBJ_Y = 0x24u,        /* word: the depth */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_LIVES = 0x82u,    /* word: negative, out of the game */
    OUT_X = 0x0280u,      /* the X of a player out of the game */
    WALK_Y = 0x00B8u,     /* the depth the walk goes to */
    EDGE_X = 0x01E0u,     /* the X where the walk ends */
    PAD_UP = 0x01u,
    PAD_DOWN = 0x02u,
    PAD_RIGHT = 0x08u,
    WALK_DONE = 0xFFFFFCFCu, /* byte: set when the first player reaches the edge */
    CAMERA_X = 0xFFFFFC22u,  /* word */
    CAMERA_X_KEPT = 0xFFFFFC1Au, /* word */
    EFFECTS = 0xFFFFFA60u,   /* thirteen objects of $20 bytes */
    EFFECT_WORDS = 0xFFFFFCA0u, /* thirteen words */
    EFFECT_COUNT = 13u,
};

/*
 * @routine $0086EA
 *
 * One frame of the walk out for the player `self` (A2), its pad word at
 * `pad` (A0; $FFFC6E or $FFFC70), which is cleared first. A player out of
 * the game (+$82 negative) is put at X $0280. Otherwise +$49 is cleared;
 * the pad goes down (bit 1) when the depth +$24 is below $B8 and up
 * (bit 0) when above (unsigned words); right (bit 3) while X +$20 is
 * below $1E0. At the edge, the first player to get there sets $FFFCFC,
 * sets bit 6 of the pad's low byte, keeps the camera X $FFFC22 at
 * $FFFC1A, starts the thirteen effect objects at $FFFA60 ($20 apart: +0
 * = 2, +$0A = $E000, +$0C = $64, +$0E = 2 * (n & 3) for n from 12 down
 * to 0, +$10 = $FFFF, +$02 = $1F0, +$06 = $40, +$1E = $1C00) with each
 * word at $FFFCA0 $0800, and steps X by 1; later frames press right. Its
 * caller ($008626's loop, for each player) reads no register it leaves.
 */
void sor2_stage_walk_out(uint32_t pad, uint32_t self) {
    sor2_w16(pad, 0u);
    if ((sor2_r16(self + OBJ_LIVES) & 0x8000u) != 0u) {
        sor2_w16(self + OBJ_X, OUT_X);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    const uint16_t y = sor2_r16(self + OBJ_Y);
    if (y < WALK_Y) {
        sor2_w8(pad, (uint8_t)(sor2_r8(pad) | PAD_DOWN));
    } else if (y > WALK_Y) {
        sor2_w8(pad, (uint8_t)(sor2_r8(pad) | PAD_UP));
    }
    if (sor2_r16(self + OBJ_X) < EDGE_X || sor2_r8(WALK_DONE) != 0u) {
        sor2_w8(pad, (uint8_t)(sor2_r8(pad) | PAD_RIGHT));
        return;
    }
    sor2_w8(WALK_DONE, 0xFFu);
    sor2_w8(pad + 1u, (uint8_t)(sor2_r8(pad + 1u) | 0x40u));
    sor2_w16(CAMERA_X_KEPT, sor2_r16(CAMERA_X));
    uint32_t obj = EFFECTS;
    uint32_t word = EFFECT_WORDS;
    for (unsigned n = EFFECT_COUNT; n-- > 0u; obj += 0x20u, word += 2u) {
        sor2_w16(obj + 0x00u, 2u);
        sor2_w16(obj + 0x0Au, 0xE000u);
        sor2_w16(obj + 0x0Cu, 0x0064u);
        sor2_w16(obj + 0x0Eu, (uint16_t)((n & 3u) * 2u));
        sor2_w16(obj + 0x10u, 0xFFFFu);
        sor2_w16(obj + 0x02u, 0x01F0u);
        sor2_w16(obj + 0x06u, 0x0040u);
        sor2_w16(obj + 0x1Eu, 0x1C00u);
        sor2_w16(word, 0x0800u);
    }
    sor2_w16(self + OBJ_X, (uint16_t)(sor2_r16(self + OBJ_X) + 1u));
}
