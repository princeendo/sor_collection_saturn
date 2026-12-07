/*
 * Enemy kind $22 (table $01751C): the state that waits to wake (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_X = 0x20u,         /* word */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_SPEED_AA = 0xAAu,  /* long */
    OBJ_WATCH = 0xCEu,     /* word: nonzero, still watching for a target */
    OBJ_WAIT = 0xD0u,      /* word: frames left once woken */
    CAMERA_X = 0xFFFFFC22u, /* word: added to X gives the screen X */
    WAKE_RANGE_X = 0x40u,
    SOUND_WAKE = 0x0001u,
};
static const int16_t WAKE_SCREEN_X = 0x0100; /* signed: the screen X at most this */

/*
 * @routine $01830E
 *
 * While +$CE is set it watches: with the screen X ($FFFC22 + X +$20, a
 * signed word) at most $100, a target ($00F234) within $40 across (its
 * D2.W, unsigned) clears +$CE; otherwise the frame ends. Then +$D0
 * counts down; at 0 the speeds +$2A, +$AA and +$2E are cleared, the
 * animation becomes $20 (facing kept), state $34, and the sound request
 * 1 (D1 = 0). The dispatcher reads no register it leaves.
 */
void sor2_kind22_wake_state(uint32_t self) {
    if (sor2_r16(self + OBJ_WATCH) != 0u) {
        const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
        if (x > WAKE_SCREEN_X) return;
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > WAKE_RANGE_X) return;
        sor2_w16(self + OBJ_WATCH, 0u);
    }
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
    sor2_w16(self + OBJ_WAIT, wait);
    if (wait != 0u) return;
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_AA, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x20u));
    sor2_w16(self + OBJ_STATE, 0x34u);
    sor2_sound_request(SOUND_WAKE);
}
