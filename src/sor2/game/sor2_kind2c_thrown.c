/*
 * Enemy kind $2C (M2.2c): a handler that the enemy dispatcher ($00DD9E)
 * reaches through its state table at $01D58E.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_VISIBLE = 0x1Eu,   /* byte; bit 0: the animation ended */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* bit 2: bouncing; bit 3: down; bit 7: thrown */
    OBJ_FLAGS_49 = 0x49u,  /* bit 3; bit 4: held; bit 7 */
    OBJ_WAIT = 0x4Au,      /* byte: frames to wait */
    OBJ_TIMER_50 = 0x50u,  /* word */
    OBJ_OFFSET_Y = 0x5Eu,  /* long: the height above the shadow */
    OBJ_6C = 0x6Cu,        /* word */
    OBJ_LIFE = 0x80u,      /* word: the health */
    OBJ_LIVES = 0x82u,     /* word */
    OBJ_DAMAGE = 0x8Eu,    /* word */
    OBJ_BAR_CELLS = 0x90u, /* word */
    OBJ_FLY = 0x92u,       /* word: the X speed of the flight */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 3 */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool faces_left(uint32_t self) { return (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u; }

/* The high word of the X speed +$40 moves by +$92: subtracted facing
 * left (+$0F bit 0), added facing right. */
static void fly(uint32_t self) {
    const uint16_t d = sor2_r16(self + OBJ_FLY);
    const uint16_t x = sor2_r16(self + OBJ_SPEED_X);
    sor2_w16(self + OBJ_SPEED_X, (uint16_t)(faces_left(self) ? x - d : x + d));
}

/* The fall: the height +$5E grows by +$2E, which grows by $4000; returns
 * whether the new +$2E is negative (the original's N after its ADDI). */
static bool fall(uint32_t self) {
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_OFFSET_Y, sor2_r32(self + OBJ_OFFSET_Y) + vz);
    const uint32_t nvz = vz + 0x4000u;
    sor2_w32(self + OBJ_SPEED_Z, nvz);
    return (int32_t)nvz < 0;
}

static bool high_negative(uint32_t self) { return (sor2_r16(self + OBJ_OFFSET_Y) & 0x8000u) != 0u; }

/*
 * @routine $01DDBC
 *
 * State $0A of kind $2C (table $01D58E): thrown, bouncing and getting
 * up. While +$4A is not 0 it counts down and nothing more. Then by +$48:
 *   bit 2 (bouncing): in the air (+$5E's high word negative) +$40's high
 *     word moves by +$92 (subtracted facing left, +$0F bit 0) and it
 *     falls ($5E += $2E, $2E += $4000); once landed +$5E is cleared and,
 *     at the animation's end (bit 0 of +$1E), animation $18, bit 2 of
 *     +$48 cleared and bit 3 set;
 *   else bit 3 (down): at the animation's end it stands (animation 0,
 *     state 2, bit 4 of +$49 cleared, bit 7 set, bit 3 of +$48 cleared,
 *     +$CE and +$D0 0, and +$50 = $14 when bit 3 of +$DE is set);
 *     before, on frame +$18 = 2 with +$16 = 1, +$40 = $FFE00000 (negated
 *     facing left);
 *   else (flying): +$40's high word moves by +$92 as above and it
 *     falls. While +$2E is negative or +$5E's high word is, only the
 *     thrown hit ($00513A, which the original jumps to) when bit 7 of
 *     +$48 is set. Landed: bit 4 of +$49 cleared; bit 7 of +$48 tested
 *     and cleared: clear, the cry ($00EADE); set, the defeated cry
 *     ($00EAEA) and the damage +$8E off the health +$80; at 0 or below
 *     (unsigned), with lives +$82 left a life is spent (+$82 - 1, health
 *     + $68, +$90 = $0C), else +$49 = 0 and state 6. Then bit 3 of +$49
 *     set, +$6C = $1509, +$92 halved (signed), bit 2 of +$48 set, +$44 =
 *     0, +$5E = -1, animation $16 and +$2E = $FFFE4000 (a bounce).
 * The dispatcher reads no register it leaves.
 */
void sor2_kind2c_thrown(uint32_t self) {
    const uint8_t wait = sor2_r8(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT, (uint8_t)(wait - 1u));
        return;
    }
    const uint8_t f48 = sor2_r8(self + OBJ_FLAGS_48);
    if ((f48 & 0x04u) != 0u) {
        if (high_negative(self)) {
            fly(self);
            if (fall(self)) return;
            if (high_negative(self)) return;
        }
        sor2_w32(self + OBJ_OFFSET_Y, 0u);
        if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) return;
        set_anim(self, 0x18u);
        clr8(self + OBJ_FLAGS_48, 0x04u);
        set8(self + OBJ_FLAGS_48, 0x08u);
        return;
    }
    if ((f48 & 0x08u) != 0u) {
        if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) != 0u) {
            set_anim(self, 0x00u);
            sor2_w16(self + OBJ_STATE, 2u);
            clr8(self + OBJ_FLAGS_49, 0x10u);
            set8(self + OBJ_FLAGS_49, 0x80u);
            clr8(self + OBJ_FLAGS_48, 0x08u);
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            if ((sor2_r8(self + OBJ_FLAGS_DE) & 0x08u) != 0u) sor2_w16(self + OBJ_TIMER_50, 0x14u);
            return;
        }
        if (sor2_r16(self + OBJ_ANIM_16) != 1u || sor2_r16(self + OBJ_FRAME) != 2u) return;
        sor2_w32(self + OBJ_SPEED_X, 0xFFE00000u);
        if (faces_left(self)) sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
        return;
    }
    fly(self);
    if (fall(self) || high_negative(self)) {
        if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) sor2_thrown_hit(self);
        return;
    }
    clr8(self + OBJ_FLAGS_49, 0x10u);
    const uint8_t g = sor2_r8(self + OBJ_FLAGS_48);
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(g & ~0x80u));
    if ((g & 0x80u) == 0u) {
        sor2_enemy_cry(self);
    } else {
        sor2_enemy_cry2(self);
        const uint16_t life = sor2_r16(self + OBJ_LIFE);
        const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
        sor2_w16(self + OBJ_LIFE, (uint16_t)(life - damage));
        if (life <= damage) {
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
    set8(self + OBJ_FLAGS_49, 0x08u);
    sor2_w16(self + OBJ_6C, 0x1509u);
    sor2_w16(self + OBJ_FLY, (uint16_t)((int16_t)sor2_r16(self + OBJ_FLY) >> 1));
    set8(self + OBJ_FLAGS_48, 0x04u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_OFFSET_Y, 0xFFFFFFFFu);
    set_anim(self, 0x16u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFE4000u);
}
