/*
 * A player's sliding attack (M2.2c): the handler that the player state
 * tables ($00B47A, $00B516) reach on the route with Max and Skate
 * (2p-ms-air).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long: this frame's X move */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7 */
    OBJ_FREEZE = 0x4Au,    /* byte: hit-stop frames */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_FLAG_9E = 0x9Eu,   /* byte */
    SLIDE_FRAME = 3u,
    SLIDE_SLOWING = 0x2000u,
};

/*
 * @routine $00B1E2
 *
 * A sliding attack of `self` (A2): the hit and held reactions first
 * ($00541A, $00552C; either taken ends the frame), then the hit-stop +$4A
 * counted down. On animation frame 3 +$49 bit 7 is set. At the
 * animation's end (+$1E bit 0) it stands: height 0, animation 0, state 2,
 * +$9E cleared. Otherwise the hit test ($004CBE, with the dispatcher's
 * D3.B `d3`), and on frame 3 +$40 moves by the X speed +$2A (back unless
 * +$0F bit 0 is set), which then slows by $2000. Its callers ($00B47A, $00B516)
 * read no register it leaves.
 */
void sor2_slide_attack_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) == SLIDE_FRAME) {
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w8(self + OBJ_FLAG_9E, 0u);
        return;
    }
    sor2_hit_test(self, d3);
    if (sor2_r16(self + OBJ_FRAME) != SLIDE_FRAME) return;
    const uint32_t v = sor2_r32(self + OBJ_SPEED_X);
    sor2_w32(self + OBJ_SPEED_X, v - SLIDE_SLOWING);
    const uint32_t x = sor2_r32(self + OBJ_MOVE_X);
    sor2_w32(self + OBJ_MOVE_X, (sor2_r8(self + OBJ_FACING) & 0x01u) == 0u ? x - v : x + v);
}
