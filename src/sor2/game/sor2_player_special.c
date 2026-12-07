/*
 * A player's special attack (M2.2c): the state handler at $00B18A that
 * the player state tables reach through $00B47A and $00B516. It costs
 * health only when it hits.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 1: the attack hit; bit 7 can be hit */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_HEIGHT = 0x5Eu,     /* long */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_9E = 0x9Eu,         /* byte */
    OBJ_HIT = 0xA6u,        /* byte: nonzero once the attack has hit */
    SPECIAL_COST = 8u,      /* health the special takes when it hits */
};

/*
 * @routine $00B18A
 *
 * `self` (A2) in its special attack. While +$4A is set it counts down.
 * At the animation's end: +$49 bit 7 set, height +$5E cleared, animation
 * | 0, state 2, +$9E cleared, and when it hit (+$A6) +$A6 is cleared and
 * the health +$80 loses 8. Before it, the hit test ($004CBE, `d3`: the
 * dispatcher's D3.B), and +$A6 = $FF when that hit (+$49 bit 1). Its
 * callers ($00B47A, $00B516) read no register it leaves.
 */
void sor2_special_attack_state(uint32_t self, uint8_t d3) {
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        sor2_hit_test(self, d3);
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) sor2_w8(self + OBJ_HIT, 0xFFu);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w8(self + OBJ_9E, 0u);
    if (sor2_r8(self + OBJ_HIT) == 0u) return;
    sor2_w8(self + OBJ_HIT, 0u);
    sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) - SPECIAL_COST));
}
