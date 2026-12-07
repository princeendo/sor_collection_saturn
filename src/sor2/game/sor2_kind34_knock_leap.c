/*
 * Enemy kind $22 (state table $01751C, M2.2c): knocked down, a leaping
 * attack and the end of an attack. The enemy dispatcher's tail $00DD9E
 * calls each through the table (JSR (A0)) with the enemy in A2; it reads
 * no register or flag a handler leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_LAUNCHED = 0x16u,   /* word: 1 once the leap is under way */
    OBJ_FRAME = 0x18u,      /* word: the animation's frame */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long: the height's speed */
    OBJ_MOVE_X = 0x40u,     /* long (its word the knock-back's) */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 2 bouncing, 3 down, 7 thrown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 3, 4 held, 7 in play */
    OBJ_FREEZE = 0x4Au,     /* byte: frames to wait */
    OBJ_50 = 0x50u,         /* word */
    OBJ_HEIGHT = 0x5Eu,     /* long; its high word the height */
    OBJ_6C = 0x6Cu,         /* word */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,      /* word */
    OBJ_DAMAGE = 0x8Eu,     /* word */
    OBJ_90 = 0x90u,         /* word */
    OBJ_92 = 0x92u,         /* word: the knock-back speed */
    OBJ_CE = 0xCEu,         /* word */
    OBJ_D0 = 0xD0u,         /* word */
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool bit8(uint32_t addr, uint8_t bits) { return (sor2_r8(addr) & bits) != 0u; }
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return bit8(self + OBJ_FLAGS_1E, 0x01u); }

/* The +$40 word += or -= the knock-back +$92, away from where self faces. */
static void knock_back(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_92);
    const uint16_t x = sor2_r16(self + OBJ_MOVE_X);
    sor2_w16(self + OBJ_MOVE_X, bit8(self + OBJ_FACING, 0x01u) ? (uint16_t)(x - d) : (uint16_t)(x + d));
}

/* Height += Y speed, speed += $4000; true when the new speed or the
 * height is negative (still in the air). */
static bool fall(uint32_t self) {
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00004000u;
    sor2_w32(self + OBJ_SPEED_Y, speed);
    if ((int32_t)speed < 0) return true;
    return (int32_t)sor2_r32(self + OBJ_HEIGHT) < 0;
}

/* $018186, the end both attacks share: +$CE and +$D0 cleared, animation
 * | 0, state 2. */
static void attack_done(uint32_t self) {
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $017C4A
 *
 * Kind $22 knocked down, as $00E964 but for its bounce and getting up.
 * While +$4A is set it counts down.
 *  - Flying (+$48 bits 2, 3 clear): it moves back and falls; in the air,
 *    thrown (+$48 bit 7) it runs the thrown hit test ($00513A, jumped
 *    to). Landed: +$49 bit 4 cleared; not thrown, its cry ($00EADE);
 *    thrown (bit 7 cleared), its second cry ($00EAEA) and the damage +$8E
 *    off the health +$80: at or below 0 (unsigned) a life is spent (+$82
 *    - 1, health + $68, +$90 = $0C) or, with none left, +$49 = 0 and
 *    state 6. Then the bounce: +$49 bit 3, +$6C = $1509, +$92 halved
 *    (signed), +$48 bit 2, depth speed 0, height $FFFFFFFF, Y speed
 *    $FFFE4000, animation | $16.
 *  - Bouncing (bit 2): with the height negative it moves back and falls,
 *    returning while in the air; then at the animation's end, animation
 *    | $18, bit 2 cleared and bit 3 set, height 0.
 *  - Down (bit 3): on frames 2-4 (+$18) it rises: +$40 = X speed +$2A,
 *    height += Y speed and Y speed += $7000; landed (height not
 *    negative) the speeds, +$40 and the height are cleared and +$16 = 1.
 *    On frame 5 with +$16 = 1 it springs: height 0, X speed $20000
 *    (negated when facing left, +$0F bit 0 clear), Y speed $FFFC0000.
 *    Then at the animation's end it gets up: animation | 0, state 2,
 *    +$49 bit 4 cleared and 7 set, +$48 bit 3 cleared, +$50 = $14.
 */
void sor2_kind34_knocked_down(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x04u)) {
        if ((int32_t)sor2_r32(self + OBJ_HEIGHT) < 0) {
            knock_back(self);
            if (fall(self)) return;
        }
        if (!last_frame(self)) return;
        set_anim(self, 0x18u);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        or8(self + OBJ_FLAGS_48, 0x08u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        return;
    }
    if (bit8(self + OBJ_FLAGS_48, 0x08u)) {
        const uint16_t frame = sor2_r16(self + OBJ_FRAME);
        if (frame == 4u || frame == 3u || frame == 2u) {
            sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
            const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
            sor2_w32(self + OBJ_SPEED_Y, speed + 0x00007000u);
            const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + speed;
            sor2_w32(self + OBJ_HEIGHT, h);
            if ((int32_t)h >= 0) {
                sor2_w32(self + OBJ_HEIGHT, 0u);
                sor2_w32(self + OBJ_MOVE_X, 0u);
                sor2_w32(self + OBJ_SPEED_X, 0u);
                sor2_w32(self + OBJ_SPEED_Y, 0u);
                sor2_w16(self + OBJ_LAUNCHED, 1u);
            }
        } else if (sor2_r16(self + OBJ_LAUNCHED) == 1u && frame == 5u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0x00020000u);
            sor2_w32(self + OBJ_SPEED_Y, 0xFFFC0000u);
            if (!bit8(self + OBJ_FACING, 0x01u)) sor2_w32(self + OBJ_SPEED_X, 0u - 0x00020000u);
        }
        if (!last_frame(self)) return;
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        clear8(self + OBJ_FLAGS_49, 0x10u);
        or8(self + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_48, 0x08u);
        sor2_w16(self + OBJ_50, 0x14u);
        return;
    }
    knock_back(self);
    if (fall(self)) {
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
 * @routine $0181A2
 *
 * Kind $22 crouching to leap: the hit and hold reactions ($00541A,
 * $00552C; either taken ends it), then at the animation's end animation
 * | $34, state $2C and height $FFF80000.
 */
void sor2_kind34_crouch(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (!last_frame(self)) return;
    set_anim(self, 0x34u);
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    sor2_w32(self + OBJ_HEIGHT, 0xFFF80000u);
}

/*
 * @routine $01804A
 *
 * Kind $22's leaping attack (`d3`: the dispatcher's D3.B, for $004FB2).
 * The hit and hold reactions first ($00541A, $00552C; either taken ends
 * it); while +$4A is set it counts down. By the animation's frame +$18:
 *  - 4: +$40 = X speed +$2A, height += Y speed, Y speed += $2000; when
 *    the new speed is not negative +$16 = 1 and the X speed is tripled.
 *  - 3: +$40 = X speed, Y speed += $12000, height += the old speed;
 *    landed (height not negative) the speeds, +$40 and height cleared,
 *    +$16 = 1.
 *  - 5 with +$16 = 1: height 0, X speed $14000 (negated facing left),
 *    Y speed $FFFB8000.
 * Then at the animation's end the attack is over ($018186: +$CE, +$D0
 * cleared, animation | 0, state 2); before it, the attack's hit test
 * ($004FB2).
 */
void sor2_kind34_leap_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_FREEZE);
    if (wait != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(wait - 1u));
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 4u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
        sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y) + 0x00002000u;
        sor2_w32(self + OBJ_SPEED_Y, speed);
        if ((int32_t)speed >= 0) {
            sor2_w16(self + OBJ_LAUNCHED, 1u);
            sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) * 3u);
        }
    } else if (frame == 3u) {
        sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
        sor2_w32(self + OBJ_SPEED_Y, speed + 0x00012000u);
        const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + speed;
        sor2_w32(self + OBJ_HEIGHT, h);
        if ((int32_t)h >= 0) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_MOVE_X, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_Y, 0u);
            sor2_w16(self + OBJ_LAUNCHED, 1u);
        }
    } else if (sor2_r16(self + OBJ_LAUNCHED) == 1u && frame == 5u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_X, 0x00014000u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFB8000u);
        if (!bit8(self + OBJ_FACING, 0x01u)) sor2_w32(self + OBJ_SPEED_X, 0u - 0x00014000u);
    }
    if (last_frame(self)) {
        attack_done(self);
        return;
    }
    sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $0184C6
 *
 * Kind $22 after an attack: at the animation's end the attack is over
 * ($018186, as $01804A's).
 */
void sor2_kind34_attack_end(uint32_t self) {
    if (last_frame(self)) attack_done(self);
}
