/*
 * Enemy kind $32 (state table $01F626, M2.2c): a leap that ends in an
 * aimed lunge, and the dash it starts. The enemy dispatcher's tail
 * $00DD9E calls each through the table (JSR (A0)) with the enemy in A2;
 * it reads no register or flag a handler leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_LAUNCHED = 0x16u,  /* word: 1 once the leap is under way */
    OBJ_FRAME = 0x18u,     /* word: the animation's frame */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_AA = 0xAAu,        /* long */
    OBJ_CE = 0xCEu,        /* word */
    OBJ_D0 = 0xD0u,        /* word */
    STATE_LUNGE = 0x36u,
    SOUND_SPRING = 0x0421u,
    SOUND_LAND = 0x0422u,
    SOUND_LUNGE = 0x021Du,
    SOUND_DASH = 0x0434u,
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }

/*
 * @routine $02051E
 *
 * Kind $32's leap. The hit and hold reactions first ($00541A, $00552C;
 * either taken ends it). By the animation's frame +$18:
 *  - 2 or 3: +$40 = X speed +$2A, Y speed += $4000, height += the old
 *    speed. Landed (height not negative): the speeds, +$40 and height
 *    cleared, +$16 = 1, sound $0422. In the air, unless already in state
 *    $36: with its target ($00F234) within 9 in Y and $64 in X it lunges
 *    (state $36): within $5A, animation | $36 and done; further,
 *    animation | $38 and sound $021D, done.
 *  - 4 with +$16 = 1: sound $0421, height 0, X speed $20000 (negated
 *    facing left, +$0F bit 0 clear), Y speed $FFFA8000.
 * Then at the animation's end ($01FF20): animation | 0, state 2, +$CE and
 * +$D0 cleared.
 */
void sor2_kind50_leap(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 2u || frame == 3u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
        sor2_w32(self + OBJ_SPEED_Y, speed + 0x00004000u);
        const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + speed;
        sor2_w32(self + OBJ_HEIGHT, h);
        if ((int32_t)h >= 0) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_MOVE_X, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_Y, 0u);
            sor2_w16(self + OBJ_LAUNCHED, 1u);
            sor2_sound_request(SOUND_LAND);
        } else if (sor2_r16(self + OBJ_STATE) != STATE_LUNGE) {
            const sor2_target_t t = sor2_pick_target(self);
            if (t.found && t.dy <= 9u && t.dx <= 0x64u) {
                if (t.dx <= 0x5Au) {
                    set_anim(self, 0x36u);
                    sor2_w16(self + OBJ_STATE, STATE_LUNGE);
                    return;
                }
                set_anim(self, 0x38u);
                sor2_w16(self + OBJ_STATE, STATE_LUNGE);
                sor2_sound_request(SOUND_LUNGE);
                return;
            }
        }
    } else if (sor2_r16(self + OBJ_LAUNCHED) == 1u && frame == 4u) {
        sor2_sound_request(SOUND_SPRING);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_X, 0x00020000u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFA8000u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_SPEED_X, 0u - 0x00020000u);
    }
    if (!last_frame(self)) return;
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
}

/*
 * @routine $0203F4
 *
 * Kind $32 winding up a dash: the hit and hold reactions first ($00541A,
 * $00552C; either taken ends it), then at the animation's end X speed
 * $70000, +$AA = $FFFFE000, +$D0 = $14, state $32, animation | $1C,
 * sound $0434.
 */
void sor2_kind50_dash_start(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (!last_frame(self)) return;
    sor2_w32(self + OBJ_SPEED_X, 0x00070000u);
    sor2_w32(self + OBJ_AA, 0xFFFFE000u);
    sor2_w16(self + OBJ_D0, 0x14u);
    sor2_w16(self + OBJ_STATE, 0x32u);
    set_anim(self, 0x1Cu);
    sor2_sound_request(SOUND_DASH);
}
