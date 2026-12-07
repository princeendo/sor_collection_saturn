/*
 * A player's special attack state (M2.2c), which the player state
 * dispatch ($00B47A, $00B516) reaches through the kinds' word tables.
 * The cartridge holds this code twice: $00B2B4 here is the same
 * instructions as $00B18A (sor2_player_special.c), for another state slot.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    OBJ_FLAGS_49 = 0x49u, /* bit 1 the attack hit, 7 a candidate */
    OBJ_FREEZE = 0x4Au,   /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,   /* long */
    OBJ_HEALTH = 0x80u,   /* word */
    OBJ_9E = 0x9Eu,       /* byte */
    OBJ_COST = 0xA6u,     /* byte: nonzero: the attack costs health at its end */
    HEALTH_COST = 8u,
};

/*
 * @routine $00B2B4
 *
 * A player's special attack: `self` (A2), with the dispatcher's D3.B
 * `d3` for the hit test. While +$4A is not 0 it counts it down and
 * waits. Until the animation ends (bit 0 of +$1E) the hit test ($004CBE),
 * and +$A6 = $FF when self's +$49 bit 1 (a hit) is set after it. At the
 * end +$49 bit 7 set, height +$5E 0, animation 0 (keeping the facing
 * bit), state 2, +$9E = 0, and when +$A6 is set it is cleared and the
 * health +$80 loses 8 (the steps of $00AE96, in another order). Its
 * callers ($00B47A, $00B516) read no register it leaves.
 */
void sor2_special_attack_state_b2b4(uint32_t self, uint8_t d3) {
    const uint8_t freeze = sor2_r8(self + OBJ_FREEZE);
    if (freeze != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(freeze - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        sor2_hit_test(self, d3);
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) sor2_w8(self + OBJ_COST, 0xFFu);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w8(self + OBJ_9E, 0u);
    if (sor2_r8(self + OBJ_COST) == 0u) return;
    sor2_w8(self + OBJ_COST, 0u);
    sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) - HEALTH_COST));
}
