/*
 * Enemy kind $32 (M2.2c): state handlers that the enemy dispatcher
 * ($00DD9E) reaches through the kind's state table at $01F626 (a long a
 * state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* bit 0 */
    OBJ_ANIM_16 = 0x16u,  /* word: frames left on the animation frame */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    OBJ_X = 0x20u,        /* long */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long: the height's speed */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_FLAGS_49 = 0x49u, /* bit 4 held, 5 holding, 7 a candidate */
    OBJ_FREEZE = 0x4Au,   /* byte: frames to wait */
    OBJ_50 = 0x50u,       /* word */
    OBJ_OFFSET_X = 0x5Au, /* long */
    OBJ_HEIGHT = 0x5Eu,   /* long; its high word the height (negative: above) */
    OBJ_HOLDING = 0x86u,  /* long: the object held */
    OBJ_SLIDE = 0xAAu,    /* long: added to the X speed while sliding */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word: a countdown */
    GRAVITY = 0x4000u,
};

static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

/* $01FF20, also the end of $01FF0C: animation 0, state 2, +$CE, +$D0 0. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
}

/*
 * @routine $0202D8
 *
 * State $2A of kind $32 (table $01F626): `self` (A2) holds +$86, with the
 * dispatcher's D3.B `d3`. The hit reaction first ($00541A; taken: nothing
 * more); then while +$4A is not 0 it counts it down and waits. When the
 * held object lets go (its +$49 bit 4 clear) self is free (code shared at
 * $01FDCE: +$49 bit 7 set, bits 4 and 5 cleared, +$CE and +$D0 0,
 * animation 0, state 2). Until the animation ends (bit 0 of +$1E) the
 * attack test ($004FB2); after, +$D0 counts down, and at 0 self takes
 * state $2C, animation | 6, X offset +$5A = the held object's X - self's
 * (longs), height word $FFC0, and the held object animation | $0E, state
 * $0E. The dispatcher reads no register it leaves.
 */
void sor2_kind32_hold_then_lift(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint8_t freeze = sor2_r8(self + OBJ_FREEZE);
    if (freeze != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(freeze - 1u));
        return;
    }
    uint32_t obj = sor2_r32(self + OBJ_HOLDING);
    if ((sor2_r8(obj + OBJ_FLAGS_49) & 0x10u) == 0u) {
        const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((f | 0x80u) & ~0x30u));
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, count);
    if (count != 0u) return;
    obj = sor2_r32(self + OBJ_HOLDING);
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    set_anim(self, 0x06u);
    sor2_w32(self + OBJ_OFFSET_X, sor2_r32(obj + OBJ_X) - sor2_r32(self + OBJ_X));
    sor2_w16(self + OBJ_HEIGHT, 0xFFC0u);
    set_anim(obj, 0x0Eu);
    sor2_w16(obj + OBJ_STATE, 0x0Eu);
}

/*
 * @routine $0207E6
 *
 * State $28 of kind $32 (table $01F626): +$50 = 2, then the shared attack
 * state $00F03A with the dispatcher's D3.B `d3`. The dispatcher reads no
 * register it leaves.
 */
void sor2_kind32_attack_state(uint32_t self, uint8_t d3) {
    sor2_w16(self + OBJ_50, 2u);
    sor2_enemy_attack(self, d3);
}

/*
 * @routine $020672
 *
 * State $38 of kind $32 (table $01F626), a sliding leap, with the
 * dispatcher's D3.B `d3`. The hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more), then the attack test ($004FB2). At the
 * animation's end (bit 0 of +$1E) it stands ($01FF20). Before, by frame
 * +$18: from 7 up it slides (+$40 = +$2A; +$2A += +$AA, and 0 when that
 * is negative; +$40 negated when it faces right); on 2 to 5 it falls
 * (+$40 = +$2A; the height +$5E falls by its speed +$2E, which grows by
 * $4000; when no longer negative +$5E, +$40, +$2A and +$2E are 0 and +$16
 * = 1). Then with +$16 = 1: on frame 9 +$50 = $1C; on 6 it leaps (+$5E =
 * 0, +$2A = $8000, +$2E = $FFFD0000, +$2A negated when it faces right);
 * on 5 it turns (+$0F bit 0 flipped). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind32_slide_leap_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_enemy_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        stand(self);
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    const bool right = (sor2_r8(self + OBJ_FACING) & 0x01u) == 0u;
    if (frame >= 7u) {
        sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t speed = sor2_r32(self + OBJ_SPEED_X) + sor2_r32(self + OBJ_SLIDE);
        sor2_w32(self + OBJ_SPEED_X, speed);
        if ((speed & 0x80000000u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u);
        if (right) sor2_w32(self + OBJ_LAST_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_LAST_SPEED_X)));
    } else if (frame >= 2u && frame <= 5u) {
        sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
        const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + vz;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_ANIM_16, 1u);
        }
    }
    if (sor2_r16(self + OBJ_ANIM_16) != 1u) return;
    if (frame == 9u) {
        sor2_w16(self + OBJ_50, 0x1Cu);
    } else if (frame == 6u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_X, 0x8000u);
        sor2_w32(self + OBJ_SPEED_Z, 0xFFFD0000u);
        if (right) sor2_w32(self + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(self + OBJ_SPEED_X)));
    } else if (frame == 5u) {
        sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) ^ 0x01u));
    }
}
