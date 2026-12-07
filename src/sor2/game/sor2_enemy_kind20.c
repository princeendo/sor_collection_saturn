/*
 * Enemy kind $20 (M2.2c): handlers that the enemy dispatcher ($00DD9E)
 * reaches through the kind's state table at $0199C0 (a long a state,
 * slot state / 2 - 1), from Stage 2 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_16 = 0x16u,         /* word */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long: the height's speed */
    OBJ_KNOCK_X = 0x40u,    /* word, added to */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 2 bouncing, 3 down, 7 thrown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 3, 4 held, 5 holding, 7 can be hit */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_50 = 0x50u,         /* word */
    OBJ_HEIGHT = 0x5Eu,     /* long; its high word the height */
    OBJ_6C = 0x6Cu,         /* word */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,      /* word */
    OBJ_HOLDING = 0x86u,    /* long: the object it holds */
    OBJ_DAMAGE = 0x8Eu,     /* word */
    OBJ_90 = 0x90u,         /* word */
    OBJ_92 = 0x92u,         /* word: the knock-back speed */
    OBJ_CE = 0xCEu,         /* word */
    OBJ_D0 = 0xD0u,         /* word */
    OBJ_DE = 0xDEu,         /* byte */
};

enum { FAST_FALL = 0x00044000 }; /* a Y speed above this (signed) ends the flight */

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool bit8(uint32_t addr, uint8_t bits) { return (sor2_r8(addr) & bits) != 0u; }
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return bit8(self + OBJ_FLAGS_1E, 0x01u); }

/* X speed's word += or -= the knock-back +$92, away from where self faces. */
static void knock_back(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_92);
    const uint16_t x = sor2_r16(self + OBJ_KNOCK_X);
    sor2_w16(self + OBJ_KNOCK_X, bit8(self + OBJ_FACING, 0x01u) ? (uint16_t)(x - d) : (uint16_t)(x + d));
}

/* Height += Y speed, then speed += $4000; returns the new speed. */
static uint32_t rise_fall(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u;
    sor2_w32(self + OBJ_SPEED_Y, speed);
    return speed;
}

static bool in_air(uint32_t self) { return (int16_t)sor2_r16(self + OBJ_HEIGHT) < 0; }

/* The bounce on landing: +$49 bit 3, +$6C = $1509, +$92 halved (signed),
 * +$48 bit 2 (bouncing), depth speed 0, height $FFFFFFFF, animation |
 * $16, Y speed $FFFE4000. */
static void bounce(uint32_t self) {
    or8(self + OBJ_FLAGS_49, 0x08u);
    sor2_w16(self + OBJ_6C, 0x1509u);
    sor2_w16(self + OBJ_92, (uint16_t)((int16_t)sor2_r16(self + OBJ_92) >> 1));
    or8(self + OBJ_FLAGS_48, 0x04u);
    sor2_w32(self + OBJ_SPEED_DEPTH, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
    set_anim(self, 0x16u);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFE4000u);
}

/*
 * @routine $01A0C6
 *
 * State $0A of kind $20: `self` (A2) knocked down. While +$4A is set it
 * counts down.
 *  - Flying (+$48 bits 2, 3 clear): animation | $1A, it moves back
 *    (+$40 by +$92) and falls (height += Y speed, speed += $4000). A
 *    speed then above $44000 (signed) catches it: +$16 = 1, state $18,
 *    +$49 bit 4 cleared and 7 set, +$48 bit 7 cleared, +$50 = $32. In
 *    the air, thrown (+$48 bit 7) it runs the thrown hit test ($00513A,
 *    jumped to). Landed: +$49 bit 4 cleared; not thrown, its cry
 *    ($00EADE); thrown (bit 7 cleared), its second cry ($00EAEA) and the
 *    damage +$8E off the health +$80: at or below 0 (unsigned) a life is
 *    spent (+$82 - 1, health + $68, +$90 = $0C) or, with none left, +$49
 *    = 0 and state 6. Then the bounce.
 *  - Bouncing (bit 2): with the height negative it moves back and falls,
 *    returning while the speed or the height is negative; then height 0
 *    and, at the animation's end, animation | $18, bit 2 cleared, bit 3
 *    set.
 *  - Down (bit 3): at the animation's end it gets up: animation | 0,
 *    state 2, +$49 bit 4 cleared and 7 set, +$48 bit 3 cleared, +$50 =
 *    $1E.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind20_knocked_down(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x04u)) {
        if (in_air(self)) {
            knock_back(self);
            if ((int32_t)rise_fall(self) < 0 || in_air(self)) return;
        }
        sor2_w32(self + OBJ_HEIGHT, 0u);
        if (!last_frame(self)) return;
        set_anim(self, 0x18u);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        or8(self + OBJ_FLAGS_48, 0x08u);
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x08u)) {
        if (!last_frame(self)) return;
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_48, 0x08u);
        sor2_w16(self + OBJ_50, 0x1Eu);
        return;
    }
    set_anim(self, 0x1Au);
    knock_back(self);
    if ((int32_t)rise_fall(self) > FAST_FALL) {
        sor2_w16(self + OBJ_16, 1u);
        sor2_w16(self + OBJ_STATE, 0x18u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        clear8(self + OBJ_FLAGS_48, 0x80u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_50, 0x32u);
        return;
    }
    if (in_air(self)) {
        if (bit8(self + OBJ_FLAGS_48, 0x80u)) sor2_thrown_hit(self);
        return;
    }
    clear8(self + OBJ_FLAGS_49, 0x10u);
    const bool thrown = bit8(self + OBJ_FLAGS_48, 0x80u);
    clear8(self + OBJ_FLAGS_48, 0x80u);
    if (!thrown) {
        sor2_enemy_cry(self);
    } else {
        sor2_enemy_cry2(self);
        const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
        const uint16_t health = sor2_r16(self + OBJ_HEALTH);
        sor2_w16(self + OBJ_HEALTH, (uint16_t)(health - damage));
        if (health <= damage) {
            const uint16_t lives = sor2_r16(self + OBJ_LIVES);
            if (lives != 0u) {
                sor2_w16(self + OBJ_LIVES, (uint16_t)(lives - 1u));
                sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) + 0x68u));
                sor2_w16(self + OBJ_90, 0x0Cu);
            } else {
                sor2_w8(self + OBJ_FLAGS_49, 0u);
                sor2_w16(self + OBJ_STATE, 6u);
            }
        }
    }
    bounce(self);
}

/*
 * @routine $01A420
 *
 * State $24 of kind $20: `self` (A2) dropping. The hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). It
 * falls (height += Y speed, speed += $4000); with the height word not
 * negative the word is cleared (the low word kept), animation | $20 and
 * state $26. The dispatcher reads no register it leaves.
 */
void sor2_kind20_drop_to_floor(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    (void)rise_fall(self);
    if (in_air(self)) return;
    sor2_w16(self + OBJ_HEIGHT, 0u);
    set_anim(self, 0x20u);
    sor2_w16(self + OBJ_STATE, 0x26u);
}

/*
 * @routine $01A45C
 *
 * State $26 of kind $20: `self` (A2) landed. The hit and held reactions
 * first ($00541A, $00552C). At the animation's end it leaps: +$D0 = $28,
 * X speed +$2A = $10000, height $FFF80000, animation | $34, state $16,
 * sound $043B. The dispatcher reads no register it leaves.
 */
void sor2_kind20_landed_leap(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (!last_frame(self)) return;
    sor2_w16(self + OBJ_D0, 0x28u);
    sor2_w32(self + OBJ_SPEED_X, 0x00010000u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFF80000u);
    set_anim(self, 0x34u);
    sor2_w16(self + OBJ_STATE, 0x16u);
    sor2_sound_request(0x043Bu);
}

/*
 * @routine $01A5CE
 *
 * States $1A and $1C of kind $20: `self` (A2) holding the object +$86.
 * The hit reaction first ($00541A; taken, it ends the frame). When it no
 * longer holds (+$49 bit 5 clear) or the object is not held (its +$49
 * bit 4 clear), it lets go ($01A840): +$CE and +$D0 cleared, +$49 bit 7
 * set and bits 4, 5 cleared, animation | 0, state 2. Otherwise +$D0
 * counts down; at 0 both lose +$49 bit 7, +$DE bit 0 is set, Y speed
 * $FFFC0000, state $2A and sound $020D. The dispatcher reads no register
 * it leaves.
 */
void sor2_kind20_hold_count(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    if (!bit8(self + OBJ_FLAGS_49, 0x20u) || !bit8(held + OBJ_FLAGS_49, 0x10u)) {
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        clear8(self + OBJ_FLAGS_49, 0x20u);
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, n);
    if (n != 0u) return;
    clear8(self + OBJ_FLAGS_49, 0x80u);
    clear8(held + OBJ_FLAGS_49, 0x80u);
    or8(self + OBJ_DE, 0x01u);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFC0000u);
    sor2_w16(self + OBJ_STATE, 0x2Au);
    sor2_sound_request(0x020Du);
}
