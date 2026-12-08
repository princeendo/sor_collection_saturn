/*
 * A player jumping with the object it holds (M2.2c): the throw in the
 * air and the landing.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au, /* long: the X speed in the air */
    OBJ_RISE = 0x2Eu,     /* long: the height's speed */
    OBJ_WAIT = 0x3Au,     /* word: frames before the jump */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_FLAGS_48 = 0x48u, /* byte; bit 2: landed */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_STEER = 0x4Bu,    /* byte: the pad's directions taken at the jump */
    OBJ_HEIGHT = 0x5Eu,   /* long: the height (negative: in the air) */
    OBJ_HELD = 0x86u,     /* long: the object held */
    HELD_STATE_10 = 0x10u,
    SHAKE = 0xFFFFFC4Cu,  /* byte */
    THROW_POINTS = 0x00C97Bu, /* the end of the points for a throw */
    GRAVITY = 0x4000u,
    STEER_STEP = 0x4000u,
    STEER_MAX = 0x00020000u,
    STEER_MIN = 0xFFFE0000u,
    SOUND_LAND = 0x0422u,
    SOUND_SLAM = 0x0426u,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

/* $00CEF0: on the ground again. */
static void land(uint32_t self, uint8_t d3) {
    sor2_sound_request(SOUND_LAND);
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(held + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(held + OBJ_HEIGHT, 0u);
    set8(self + OBJ_FLAGS_48, 0x04u);
    if ((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) != 0x52u) {
        sor2_leap_done(self);
        return;
    }
    sor2_w16(self + OBJ_WAIT, 0x0Au);
    sor2_w8(SHAKE, 0x1Fu);
    sor2_sound_request(SOUND_SLAM);
    sor2_hit_test(self, d3);
}

/*
 * @routine $00CDB2
 *
 * A player `self` (A2) jumping with the object it holds (+$86): a hit
 * ($00541A) takes over. While +$3A counts down (not negative) the pad's
 * left or right (bits 2, 3 of `buttons`, D7.W) store its high byte in
 * +$4B. Once landed (bit 2 of +$48): that bit cleared, bit 7 of +$49
 * set, animation 0, state 2. In the air: the height +$5E += the rise
 * +$2E, then +$2E += $4000; on the way down at or below the ground it
 * lands ($00CEF0: sound $0422, both objects' +$44 and +$5E cleared, bit
 * 2 of +$48 set; with animation $52 a slam: +$3A = $0A, $FFFC4C = $1F,
 * sound $0426 and the hit test $004CBE with the caller's D3.B `d3`;
 * otherwise stand again, $00C836). Above the ground with button bit 4
 * it throws once the rise allows (facing away: rising; facing the same
 * way: falling): the points at $00C97B ($001BB8), animation $50 or $52
 * and the flags of both. Otherwise it steers by +$4B (bit 3: X speed
 * +$2A up by $4000 below $20000, bit 2: down by $4000 above -$20000;
 * either adds the stepped speed to +$40) and, unless the held object
 * is in state $10, that object follows: its +$5E and +$40 are self's,
 * +$44 cleared, and it moves ($00D6C8). The player dispatcher reads no
 * register it leaves.
 */
void sor2_hold_jump_state(uint32_t self, uint16_t buttons, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
    sor2_w16(self + OBJ_WAIT, wait);
    if ((wait & 0x8000u) == 0u) {
        if ((buttons & 0x0Cu) != 0u) sor2_w8(self + OBJ_STEER, (uint8_t)(buttons >> 8));
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) {
        clear8(self + OBJ_FLAGS_48, 0x04u);
        set8(self + OBJ_FLAGS_49, 0x80u);
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + rise);
    const uint32_t next = rise + GRAVITY;
    sor2_w32(self + OBJ_RISE, next);
    if ((next & 0x80000000u) == 0u && (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u) {
        land(self, d3);
        return;
    }
    const uint8_t steer = (uint8_t)(sor2_r8(self + OBJ_STEER) & 0x0Cu);
    if (sor2_r16(self + OBJ_HEIGHT) != 0u && (buttons & 0x10u) != 0u) {
        const bool rising = (sor2_r16(self + OBJ_RISE) & 0x8000u) != 0u;
        if (((sor2_r16(self + OBJ_ANIM) ^ sor2_r16(held + OBJ_ANIM)) & 1u) != 0u) {
            if (rising) {
                sor2_add_score(self, THROW_POINTS);
                set_anim(self, 0x50u);
                set8(held + OBJ_FLAGS_48, 0x80u);
                clear8(self + OBJ_FLAGS_49, 0x20u);
                clear8(self + OBJ_FLAGS_49, 0x80u);
                clear8(held + OBJ_FLAGS_49, 0x80u);
                return;
            }
        } else if (!rising) {
            sor2_add_score(self, THROW_POINTS);
            clear8(self + OBJ_FLAGS_49, 0x80u);
            set8(held + OBJ_FLAGS_49, 0x80u);
            set_anim(self, 0x52u);
            set_anim(held, 0x2Eu);
            return;
        }
    }
    uint32_t speed = sor2_r32(self + OBJ_SPEED_2A);
    if ((steer & 0x08u) != 0u) {
        speed += STEER_STEP;
        if ((int32_t)speed < (int32_t)STEER_MAX) sor2_w32(self + OBJ_SPEED_2A, speed);
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + speed);
    } else if ((steer & 0x04u) != 0u) {
        speed -= STEER_STEP;
        if ((int32_t)speed > (int32_t)STEER_MIN) sor2_w32(self + OBJ_SPEED_2A, speed);
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + speed);
    }
    if (sor2_r16(held + OBJ_STATE) == HELD_STATE_10) return;
    sor2_w32(held + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT));
    sor2_w32(held + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(held + OBJ_SPEED_Y, 0u);
    const sor2_left_t in = {d3, 0u, 0u, 0u, 0u, 0u};
    (void)sor2_player_move_bounded(held, in);
}
