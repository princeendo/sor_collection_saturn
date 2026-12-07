/*
 * Enemy kind $32 (the state table at $01F626), M2.2c: its state $0A.
 * The enemy pass ($00DD8A) calls it through the table (JSR (A0)) with
 * the object in A2 and reads no register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_LOOP = 0x16u,      /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_SPEED_KEEP = 0x2Au, /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the height speed */
    OBJ_SPEED_X = 0x40u,   /* long (a word: its whole part) */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7 thrown, 6, 3 getting up, 2 bounced */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be grabbed, 4 held, 3 */
    OBJ_COUNT_4A = 0x4Au,  /* byte: frames to wait */
    OBJ_COUNT_50 = 0x50u,  /* word */
    OBJ_HEIGHT = 0x5Eu,    /* long: negative, off the ground */
    OBJ_6C = 0x6Cu,        /* word */
    OBJ_LIFE = 0x80u,      /* word */
    OBJ_LIVES = 0x82u,     /* word */
    OBJ_DAMAGE = 0x8Eu,    /* word */
    OBJ_BAR_CELLS = 0x90u, /* word */
    OBJ_KNOCK_X = 0x92u,   /* word: the fall's X speed, halved at each bounce */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    SOUND_LAND = 0x0422u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void anim(uint32_t self, uint16_t a) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | a));
}

/* +$40's whole part moved by +$92 against the facing (less facing left). */
static void push_x(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_KNOCK_X);
    const uint16_t x = sor2_r16(self + OBJ_SPEED_X);
    sor2_w16(self + OBJ_SPEED_X, (sor2_r8(self + OBJ_FACING) & 1u) != 0u ? (uint16_t)(x - d) : (uint16_t)(x + d));
}

/* The height +$5E moved by the height speed +$2E, which grows by `g`;
 * returns the new +$2E (the original tests its sign). */
static uint32_t fall_step(uint32_t self, uint32_t g) {
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    sor2_w32(self + OBJ_SPEED_Z, vz + g);
    return vz + g;
}

/* $0200C0: getting up (+$48 bit 3), with a hop on frame 5 of loop 1. */
static void get_up(uint32_t self) {
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 4u || frame == 3u || frame == 2u) {
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_KEEP));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + 0x3000u);
        const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, h);
        if ((h & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_KEEP, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_LOOP, 1u);
        }
    } else if (sor2_r16(self + OBJ_LOOP) == 1u && frame == 5u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_KEEP, 0x00020000u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFE8000u);
        if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) {
            sor2_w32(self + OBJ_SPEED_KEEP, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_KEEP)));
        }
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    clr8(self + OBJ_FLAGS_49, 0x10u);
    or8(self + OBJ_FLAGS_49, 0x80u);
    clr8(self + OBJ_FLAGS_48, 0x08u);
    sor2_w16(self + OBJ_COUNT_50, 0x14u);
}

/*
 * @routine $01FF3C
 *
 * Kind $32, state $0A: knocked down. While +$4A is not 0 it counts down.
 * Falling (neither +$48 bit 2 nor 3): +$40's whole part moves by +$92
 * (less facing left, +$0F bit 0), the height +$5E by +$2E, which grows by
 * $4000; still in the air (+$2E or +$5E negative) a thrown one (+$48 bit
 * 7) runs the thrown hit test ($00513A). On the ground, +$49 bit 4 is
 * cleared, and: not thrown, its cry ($00EADE); thrown with +$48 bit 6
 * (both cleared), sound $0422 and it lands to its feet (height 0, +$CE
 * = 0, +$D0 = $14, animation $22, state $24, +$49 bit 4 cleared and bit 7
 * set, +$48 bit 3 cleared; nothing more); thrown without it, its second
 * cry ($00EAEA) and the damage +$8E off the health +$80: not above it
 * (unsigned), a life is spent when +$82 is not 0 (+$82 - 1, health +
 * $68, +$90 = $0C), else +$49 = 0 and state 6. Then the bounce: +$49
 * bit 3, +$6C = $1509, +$92 halved (ASR), +$48 bit 2, Y speed 0, height
 * -1, animation $16, height speed $FFFE4000. Bounced (+$48 bit 2): the
 * fall again until the height is not negative and the animation has
 * ended, then animation $18, +$48 bit 2 cleared and bit 3 set, height 0.
 * Getting up (+$48 bit 3): $0200C0.
 */
void sor2_kind50_fall(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_COUNT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_COUNT_4A, (uint8_t)(wait - 1u));
        return;
    }
    const uint8_t f48 = sor2_r8(self + OBJ_FLAGS_48);
    if ((f48 & 0x04u) != 0u) {
        if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) {
            push_x(self);
            if ((fall_step(self, 0x4000u) & 0x80000000u) != 0u) return;
        }
        if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) return;
        if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
        anim(self, 0x18u);
        clr8(self + OBJ_FLAGS_48, 0x04u);
        or8(self + OBJ_FLAGS_48, 0x08u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        return;
    }
    if ((f48 & 0x08u) != 0u) {
        get_up(self);
        return;
    }
    push_x(self);
    if ((fall_step(self, 0x4000u) & 0x80000000u) != 0u || (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) {
        if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) sor2_thrown_hit(self);
        return;
    }
    clr8(self + OBJ_FLAGS_49, 0x10u);
    const uint8_t thrown = (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & 0x80u);
    clr8(self + OBJ_FLAGS_48, 0x80u);
    if (thrown == 0u) {
        sor2_enemy_cry(self);
    } else {
        const uint8_t to_feet = (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & 0x40u);
        clr8(self + OBJ_FLAGS_48, 0x40u);
        if (to_feet != 0u) {
            sor2_sound_request(SOUND_LAND);
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0x14u);
            anim(self, 0x22u);
            sor2_w16(self + OBJ_STATE, 0x24u);
            clr8(self + OBJ_FLAGS_49, 0x10u);
            or8(self + OBJ_FLAGS_49, 0x80u);
            clr8(self + OBJ_FLAGS_48, 0x08u);
            return;
        }
        sor2_enemy_cry2(self);
        const uint16_t life = sor2_r16(self + OBJ_LIFE);
        const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
        sor2_w16(self + OBJ_LIFE, (uint16_t)(life - damage));
        if (!(life > damage)) {
            if (sor2_r16(self + OBJ_LIVES) != 0u) {
                sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u));
                sor2_w16(self + OBJ_LIFE, (uint16_t)(sor2_r16(self + OBJ_LIFE) + 0x68u));
                sor2_w16(self + OBJ_BAR_CELLS, 0x0Cu);
            } else {
                sor2_w8(self + OBJ_FLAGS_49, 0u);
                sor2_w16(self + OBJ_STATE, 6u);
            }
        }
    }
    or8(self + OBJ_FLAGS_49, 0x08u);
    sor2_w16(self + OBJ_6C, 0x1509u);
    sor2_w16(self + OBJ_KNOCK_X, (uint16_t)((int16_t)sor2_r16(self + OBJ_KNOCK_X) >> 1));
    or8(self + OBJ_FLAGS_48, 0x04u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
    anim(self, 0x16u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFE4000u);
}
