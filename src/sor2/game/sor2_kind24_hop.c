/*
 * SoR2 native game logic: enemy kind $18 (table $016B6A), its hop attack
 * and the end of its call to the object at +$AA (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 faces left */
    OBJ_ANIM_STEP = 0x16u, /* word: the animation's step */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_SPEED_2A = 0x2Au,  /* long: the hop's X speed */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the hop's fall speed */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_LINKED_4C = 0x4Cu, /* word, in the object at +$AA */
    OBJ_PAUSE = 0x4Au,     /* byte: frames of hit pause */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height offset, 0 or below */
    OBJ_LINKED = 0xAAu,    /* long: an object it works with */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    OBJ_D4 = 0xD4u,        /* word */
    STATE_FREE = 0x02u,
    STATE_CALL = 0x20u,
    ANIM_CALL = 0x36u,
    CALL_WAIT = 0x78u,
    LINKED_WAIT = 0x96u,
    HOP_X = 0x00020000u,
    HOP_Z = 0xFFFB0000u,
    GRAVITY = 0x4000u,
    STATE_HOP = 0x18u,
    STATE_HOP_AGAIN = 0x1Au,
    ANIM_HOP_AGAIN = 0x30u,
    HOP_RANGE_X = 0x6Eu,
    HOP_RANGE_Y = 0x07u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $0170F4
 *
 * State $1E of kind $18 (table $016B6A): after the hit and held reactions
 * ($00541A, $00552C; either taken ends the frame), at the animation's
 * end (bit 0 of +$1E) animation $36 (keeping the facing bit), state $20,
 * +$D4 cleared, +$D0 = $78, and +$4C = $96 in the object at +$AA. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind24_call(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) return;
    set_anim(self, ANIM_CALL);
    sor2_w16(self + OBJ_STATE, STATE_CALL);
    sor2_w16(self + OBJ_D4, 0u);
    sor2_w16(self + OBJ_WAIT, CALL_WAIT);
    sor2_w16(sor2_r32(self + OBJ_LINKED) + OBJ_LINKED_4C, LINKED_WAIT);
}

/* $017320: at the animation's end back to state 2 (animation 0, +$CE and
 * +$D0 cleared); before it the attack hits the players ($004FB2). */
static void hop_attack_or_end(uint32_t self, uint8_t d3) {
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, STATE_FREE);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
}

/*
 * @routine $0172EA
 *
 * State $18 of kind $18 (table $016B6A): a hop attack. After the hit and
 * held reactions ($00541A, $00552C; either taken ends the frame), a hit
 * pause +$4A counts down first. On animation step 1 frame 3 the hop
 * starts: height 0, X speed +$2A $00020000 (negated when facing right,
 * bit 0 of +$0F clear), fall speed +$2E $FFFB0000. On frame 2 it is in
 * the air: X speed +$40 takes +$2A, the height +$5E gains +$2E, which
 * gains $4000; landing (the height not negative) clears the height and
 * the speeds and sets step +$16 to 1. Still in the air, when not in state
 * $1A and a target ($00F234) is within 7 in depth and $6E across
 * (unsigned) it hops again: animation $30, state $1A, nothing more. Then
 * (each of these but the hop again) at the animation's end it goes back
 * to state 2 (animation 0, +$CE and +$D0 cleared); before it its attack
 * hits the players ($004FB2, with the dispatcher's D3.B `d3`, or after
 * the target check its D3.B: |dY|, $FF with none). The dispatcher reads
 * no register it leaves.
 */
void sor2_kind24_hop(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t pause = sor2_r8(self + OBJ_PAUSE);
    if (pause != 0u) {
        sor2_w8(self + OBJ_PAUSE, (uint8_t)(pause - 1u));
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (frame == 2u) {
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
        const uint32_t fall = sor2_r32(self + OBJ_SPEED_Z);
        sor2_w32(self + OBJ_SPEED_Z, fall + GRAVITY);
        const uint32_t height = sor2_r32(self + OBJ_HEIGHT) + fall;
        sor2_w32(self + OBJ_HEIGHT, height);
        if ((height & 0x80000000u) == 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w32(self + OBJ_SPEED_X, 0u);
            sor2_w32(self + OBJ_SPEED_2A, 0u);
            sor2_w32(self + OBJ_SPEED_Z, 0u);
            sor2_w16(self + OBJ_ANIM_STEP, 1u);
        } else if (sor2_r16(self + OBJ_STATE) != STATE_HOP_AGAIN) {
            const sor2_target_t t = sor2_pick_target(self);
            if (t.found && t.dy <= HOP_RANGE_Y && t.dx <= HOP_RANGE_X) {
                set_anim(self, ANIM_HOP_AGAIN);
                sor2_w16(self + OBJ_STATE, STATE_HOP_AGAIN);
                return;
            }
            /* $004FB2 below then reads $00F234's D3.B: |dY|, or $FF
             * (no player in play). */
            d3 = t.found ? (uint8_t)t.dy : 0xFFu;
        }
    } else if (sor2_r16(self + OBJ_ANIM_STEP) == 1u && frame == 3u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        sor2_w32(self + OBJ_SPEED_2A, HOP_X);
        sor2_w32(self + OBJ_SPEED_Z, HOP_Z);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_SPEED_2A, 0u - HOP_X);
    }
    hop_attack_or_end(self, d3);
}
