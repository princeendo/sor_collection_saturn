/*
 * Kind $24's spring at a player (table $011DB0, M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height above the shadow (negative: up) */
    OBJ_RISE = 0xAAu,      /* long: the Z speed */
    OBJ_STEP = 0xCEu,      /* word: 0 to face, 1 in the air, 2 landed */
    RISE_START = 0xFFFD8000u,
    GRAVITY = 0x00004000u,
};

/*
 * @routine $0127EC
 *
 * A state of kind $24 (table $011DB0) for `self` (A2): after the hit
 * reaction ($00541A), the wait ($0127B4) and, on the ground (+$5E 0),
 * the held reaction ($00552C) (any taken: nothing more). Step +$CE 0:
 * the strict target ($00F342) and its facing bit (D1 bit 0: the target
 * not to the left; $0F's bit when there is none) into the animation's
 * bit 0, step 1 and the Z speed +$AA = $FFFD8000. Otherwise, when the
 * animation has ended (+$1E bit 0): step 0, animation 0 with its facing,
 * state 2. Else in the air, or on the ground in step 1 at frame 3, the
 * height +$5E grows by +$AA, which grows by $4000; landed (not negative)
 * +$5E and +$AA cleared and step 2. Then the attack on the players
 * ($004FB2, with the dispatcher's D3.B `d3`). The dispatcher reads no
 * register it leaves.
 */
void sor2_kind24_spring_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_kind24_wait(self)) return;
    if (sor2_r32(self + OBJ_HEIGHT) == 0u && sor2_hold_reaction(self)) return;
    const uint16_t step = sor2_r16(self + OBJ_STEP);
    if (step == 0u) {
        const sor2_target_t t = sor2_pick_target_strict(self);
        const uint8_t dirs = t.found ? t.dirs : 0x0Fu;
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 0x01u)));
        sor2_w16(self + OBJ_STEP, 1u);
        sor2_w32(self + OBJ_RISE, RISE_START);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_STEP, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
        sor2_w16(self + OBJ_STATE, 0x0002u);
        return;
    }
    if (sor2_r32(self + OBJ_HEIGHT) != 0u || (step != 2u && sor2_r16(self + OBJ_FRAME) == 3u)) {
        const uint32_t vz = sor2_r32(self + OBJ_RISE);
        sor2_w32(self + OBJ_RISE, vz + GRAVITY);
        const uint32_t y = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, y);
        if ((int32_t)y >= 0) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_RISE, 0u);
            sor2_w16(self + OBJ_STEP, 2u);
        }
    }
    sor2_enemy_hit_test(self, d3);
}
