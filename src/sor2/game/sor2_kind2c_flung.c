/*
 * SoR2 native game logic: enemy kind $2C (table $01D58E; M2.2c) flung
 * across the stage as a thrown object.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM_END = 0x1Eu,  /* byte */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long: the X velocity the area move applies */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_FLIGHT = 0x52u,    /* byte: frames of flight left */
};

/*
 * @routine $01E050
 *
 * Kind $2C flung: the thrown hit test ($004B92), then +$40 = +$2A. +$52
 * counts down; at 0, or off screen in X ($010F3E), or with X clamped by
 * the walkable area ($00EDDC, the original's D5.B) it stops: state 0,
 * +$49 and +$1E cleared. The dispatcher reads no register it leaves.
 */
void sor2_kind2c_flung_state(uint32_t self) {
    sor2_thrown_hit_test(self);
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    const uint8_t left = (uint8_t)(sor2_r8(self + OBJ_FLIGHT) - 1u);
    sor2_w8(self + OBJ_FLIGHT, left);
    if (left != 0u && !sor2_kind44_off_screen(self) && sor2_move_in_area(self).clamped == 0u) return;
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_ANIM_END, 0u);
}
