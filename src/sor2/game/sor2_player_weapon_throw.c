/*
 * SoR2 native game logic: a player throwing the weapon it carries
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_SCREEN_X = 0x02u,  /* long */
    OBJ_SCREEN_Y = 0x06u,  /* long */
    OBJ_KIND = 0x0Cu,      /* word: the weapon's kind, $3C up in twos */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 faces left */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0 the animation ended; bit 4 (weapon) */
    OBJ_X = 0x20u,         /* long: X in the stage, 16.16 */
    OBJ_Y = 0x24u,         /* long */
    OBJ_SPEED_2A = 0x2Au,  /* long: the thrown weapon's X speed */
    OBJ_2E = 0x2Eu,        /* word */
    OBJ_30 = 0x30u,        /* word */
    OBJ_FLAGS_32 = 0x32u,  /* byte: bit 0 carrying (the player) / carried (the weapon) */
    OBJ_LINKED = 0x34u,    /* long: the weapon carried */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    WEAPON_FIRST_KIND = 0x3Cu,
    THROWS = 0x00C718u,    /* by (kind - $3C) * 4: animation word, X speed long, +$30 word */
    THROW_STATE = 0x06u,
    THROW_FRAME = 0x02u,
    THROW_X = 0xFFC40000u,
    THROW_HEIGHT = 0xFFCC0000u,
    SOUND_THROW = 0x0424u,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @routine $00C656
 *
 * A player's state that throws the weapon it carries (from the state
 * tables at $00B4C4). On animation frame 2, while bit 0 of +$32 is set
 * (cleared here), the weapon at +$34 is let go: its bit 0 of +$32
 * cleared, X +$20 and Y +$24 the player's, state 6, bit 4 of +$1E set;
 * with e = THROWS + (its kind +$0C - $3C) * 4, its animation the word at
 * e with the player's facing bit, X speed +$2A the long at e + 2, +$2E
 * cleared, +$30 the word at e + 6, height +$5E $FFCC0000, +$5A cleared;
 * its X moves by $FFC40000 (the move and the speed negated when it faces
 * left), the screen X +$02 and Y +$06 follow, and sound $0424 is
 * requested. On another frame at the animation's end (bit 0 of +$1E) the
 * player goes back to state 2 (animation 0, keeping the facing bit).
 * Otherwise (and on frame 2 with nothing carried) only the hit reaction
 * ($00541A) runs. The dispatcher reads no register it leaves.
 */
void sor2_player_weapon_throw(uint32_t self) {
    if (sor2_r16(self + OBJ_FRAME) != THROW_FRAME) {
        if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
            sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
            sor2_w16(self + OBJ_STATE, 2u);
            return;
        }
        (void)sor2_hit_reaction(self);
        return;
    }
    const uint8_t carry = sor2_r8(self + OBJ_FLAGS_32);
    clr8(self + OBJ_FLAGS_32, 0x01u);
    if ((carry & 0x01u) == 0u) {
        (void)sor2_hit_reaction(self);
        return;
    }
    const uint32_t weapon = sor2_r32(self + OBJ_LINKED);
    clr8(weapon + OBJ_FLAGS_32, 0x01u);
    sor2_w32(weapon + OBJ_X, sor2_r32(self + OBJ_X));
    sor2_w32(weapon + OBJ_Y, sor2_r32(self + OBJ_Y));
    sor2_w16(weapon + OBJ_STATE, THROW_STATE);
    set8(weapon + OBJ_ANIM_END, 0x10u);
    const uint16_t at = (uint16_t)((uint16_t)(sor2_r16(weapon + OBJ_KIND) - WEAPON_FIRST_KIND) << 2);
    const uint32_t e = (uint32_t)((int32_t)THROWS + (int16_t)at);
    const uint8_t *row = sor2_data(e, 8u);
    sor2_w16(weapon + OBJ_ANIM, (uint16_t)(sor2_be16(row) | (sor2_r16(self + OBJ_ANIM) & 1u)));
    sor2_w32(weapon + OBJ_SPEED_2A, sor2_be32(row + 2));
    sor2_w16(weapon + OBJ_2E, 0u);
    sor2_w16(weapon + OBJ_30, sor2_be16(row + 6));
    uint32_t move = THROW_X;
    sor2_w32(weapon + OBJ_HEIGHT, THROW_HEIGHT);
    sor2_w32(weapon + OBJ_OFFSET_X, 0u);
    if ((sor2_r8(weapon + OBJ_FACING) & 0x01u) != 0u) {
        move = 0u - move;
        sor2_w32(weapon + OBJ_SPEED_2A, 0u - sor2_r32(weapon + OBJ_SPEED_2A));
    }
    sor2_w32(weapon + OBJ_X, sor2_r32(weapon + OBJ_X) + move);
    sor2_w32(weapon + OBJ_SCREEN_X, sor2_r32(weapon + OBJ_X));
    sor2_w32(weapon + OBJ_SCREEN_Y, sor2_r32(weapon + OBJ_Y));
    sor2_sound_request(SOUND_THROW);
}
