/*
 * SoR2 native game logic: the object kind $30 (table $01E674) dropped
 * (Japan only, M2.3-jp-throw).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_1E = 0x1Eu,       /* byte; bit 4: shown */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Y = 0x2Eu,  /* long */
    OBJ_COUNT = 0x3Au,    /* word: ground touches left (1: no bounce), then frames left */
    OBJ_PUSH_X = 0x40u,   /* long: this frame's move */
    OBJ_PUSH_Y = 0x44u,   /* long */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_HEIGHT = 0x5Eu,   /* long: negative above the ground */
    GRAVITY = 0x4000u,
    LIE_FRAMES = 0x1Eu,
};

/*
 * @routine $01EE8C
 *
 * Kind $30's state $20. While its X speed +$2A is not 0 it moves by it
 * (+$40), the height +$5E gains the Y speed +$2E, which then gains $4000.
 * On the ground (the height not negative) the height is 0 and +$3A counts
 * down: at 0 it lies still (+$2A = 0, +$3A = $1E), else it bounces with a
 * quarter of the speed (never in the game: $01ED60 sets 1). Lying still
 * it blinks (+$1E bit 4) as +$3A counts down; at 0 +$40, +$44, +$5E, its
 * state, +$49 and +$1E are cleared. The item pass reads no register it
 * leaves.
 */
void sor2_kind48_dropped_state(uint32_t self) {
    const uint32_t speed_x = sor2_r32(self + OBJ_SPEED_X);
    if (speed_x != 0u) {
        sor2_w32(self + OBJ_PUSH_X, speed_x);
        const uint32_t speed_y = sor2_r32(self + OBJ_SPEED_Y);
        sor2_w32(self + OBJ_SPEED_Y, speed_y + GRAVITY);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + speed_y;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) != 0u) return;
        sor2_w32(self + OBJ_HEIGHT, 0u);
        const uint16_t touches = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
        sor2_w16(self + OBJ_COUNT, touches);
        if (touches != 0u) {
            sor2_w32(self + OBJ_SPEED_Y, 0u - (uint32_t)((int32_t)(speed_y + GRAVITY) >> 2));
            return;
        }
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w16(self + OBJ_COUNT, LIE_FRAMES);
        return;
    }
    const uint16_t frames = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, frames);
    if (frames != 0u) {
        sor2_w8(self + OBJ_1E, (uint8_t)(sor2_r8(self + OBJ_1E) ^ 0x10u));
        return;
    }
    sor2_w32(self + OBJ_PUSH_X, 0u);
    sor2_w32(self + OBJ_PUSH_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_1E, 0u);
}
