/*
 * Enemy movement (M2.2b).
 */
#include "sor2_game.h"

enum {
    OBJ_ANIM = 0x0Eu,     /* bit 0: faces left */
    OBJ_X = 0x20u,        /* shadow position, longs */
    OBJ_Y = 0x24u,
    OBJ_SPEED_X = 0x40u,  /* velocity, longs */
    OBJ_SPEED_Y = 0x44u,
    OBJ_WALKED = 0xD0u,   /* word: the walk counter */
    OBJ_DIR = 0xD2u,      /* word: direction, & 7 */
    OBJ_WALK = 0xD6u,     /* word: speed in 1/16 pixel */
    STEP_SIGNS = 0x00EF90u, /* per direction: dY, dX sign bytes (-1, 0, 1) */
};

/* The step for a sign byte: 0 for 0, else step with the byte's sign. */
static uint32_t signed_step(uint8_t sign, uint32_t step) {
    if (sign == 0u) return 0u;
    return (sign & 0x80u) != 0u ? 0u - step : step;
}

/*
 * @routine $00EFA0
 *
 * One step of the enemy `self` (A2) walking in direction +$D2 & 7 at
 * speed +$D6 (the step is the speed << 16, arithmetic >> 4): the signs from
 * $00EF90 add it to the Y and X velocities (+$44, +$40). The animation +$0E
 * keeps its facing bit and is ORed with `anim` (D3.W) when the enemy walks
 * the way it faces (facing right: X step not negative; facing left: X step
 * negative), else with 2. Then $00EDDC moves it inside the walkable area;
 * when that clamped X, or neither position long changed, the walk counter
 * +$D0 is cleared. Returns $00EDDC's result, which the original leaves in
 * D5.B and D3.B.
 */
sor2_area_t sor2_enemy_walk_step(uint32_t self, uint16_t anim) {
    const uint8_t *signs = sor2_data(STEP_SIGNS + 2u * (sor2_r16(self + OBJ_DIR) & 7u), 2u);
    const uint32_t step = (uint32_t)((int32_t)((uint32_t)sor2_r16(self + OBJ_WALK) << 16) >> 4);
    sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_Y) + signed_step(signs[0], step));
    const uint32_t dx = signed_step(signs[1], step);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + dx);
    const uint16_t facing = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u);
    const bool backwards = facing != 0u ? (dx & 0x80000000u) == 0u : (dx & 0x80000000u) != 0u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(facing | (backwards ? 2u : anim)));
    const uint32_t old_x = sor2_r32(self + OBJ_X);
    const uint32_t old_y = sor2_r32(self + OBJ_Y);
    const sor2_area_t r = sor2_move_in_area(self);
    if (r.clamped != 0u || (old_x == sor2_r32(self + OBJ_X) && old_y == sor2_r32(self + OBJ_Y))) {
        sor2_w16(self + OBJ_WALKED, 0u);
    }
    return r;
}
