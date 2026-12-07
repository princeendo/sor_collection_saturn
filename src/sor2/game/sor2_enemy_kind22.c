/*
 * Enemy kinds $16, $34 and $36 (M2.2c): handlers that the enemy
 * dispatcher ($00DD9E) reaches through their shared state table at
 * $01A976 (a long a state, slot state / 2 - 1), from Stage 3 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_TAG = 0x0Au,        /* word */
    OBJ_KIND = 0x0Cu,       /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_16 = 0x16u,         /* word */
    OBJ_FRAME = 0x18u,      /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_POS_X = 0x02u,      /* long */
    OBJ_X = 0x20u,          /* long: the shadow's X */
    OBJ_ATTACK_Z = 0x28u,   /* word */
    OBJ_SPEED_X = 0x2Au,    /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long */
    OBJ_FLAGS_32 = 0x32u,   /* byte */
    OBJ_LINKED = 0x34u,     /* long */
    OBJ_TIMER_52 = 0x52u,   /* byte */
    OBJ_OFFSET_X = 0x5Au,   /* long */
    OBJ_HEIGHT = 0x5Eu,     /* long */
    OBJ_BOX_66 = 0x66u,     /* words: the box */
    OBJ_BOX_68 = 0x68u,
    OBJ_BOX_6A = 0x6Au,
    OBJ_CE = 0xCEu,         /* word */
    OBJ_D0 = 0xD0u,         /* word */
    OBJ_D4 = 0xD4u,         /* word: a countdown */
    THROWN_KIND = 0x16u,    /* the thrown object's kind */
    THROWN_STATE = 0x22u,
    THROW_SOUND = 0x0424u,
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }

/*
 * @routine $01C0E6
 *
 * State $4A: at the animation's end `self` (A2) stands again (animation
 * | 0, state 2); before it, the hit and held reactions ($00541A,
 * $00552C). The dispatcher reads no register it leaves.
 */
void sor2_kind22_recover(uint32_t self) {
    if (last_frame(self)) {
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    (void)sor2_hold_reaction(self);
}

/*
 * @routine $01BFD6
 *
 * State $3A: the hit and held reactions first ($00541A, $00552C; either
 * taken ends the frame); +$D4 counts down, and at 0 `self` (A2) leaps:
 * animation | $32, state $3C, height $FFFC0000. The dispatcher reads no
 * register it leaves.
 */
void sor2_kind22_crouch(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_D4) - 1u);
    sor2_w16(self + OBJ_D4, n);
    if (n != 0u) return;
    set_anim(self, 0x32u);
    sor2_w16(self + OBJ_STATE, 0x3Cu);
    sor2_w32(self + OBJ_HEIGHT, 0xFFFC0000u);
}

/* $01BB02: throw an object from a free item slot ($010F6C): linked back
 * to self, kind $16, self's +$0A less bits 13 and 14, +$1E = $1C, +$32
 * bit 1, at self's shadow offset by ($FFCA0000, $FFC50000) ($010FC8),
 * animation $40 facing as self ($011004), state $22, box words 8,
 * height of attack $10, speeds $FFF80000 (X; negated, and the animation's
 * bit 0 set, when self faces left) and $4000 (Y), its offset +$5A moved
 * into its X (+$20 and +$02), +$52 = $3C, and sound $0424. No free slot:
 * nothing. */
static void throw_object(uint32_t self) {
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return;
    const uint32_t obj = s.obj;
    sor2_w32(obj + OBJ_LINKED, self);
    sor2_w16(obj + OBJ_KIND, THROWN_KIND);
    sor2_w16(obj + OBJ_TAG, sor2_r16(self + OBJ_TAG));
    sor2_w16(obj + OBJ_TAG, (uint16_t)(sor2_r16(obj + OBJ_TAG) & 0x9FFFu));
    sor2_w8(obj + OBJ_FLAGS_1E, 0x1Cu);
    sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x02u));
    sor2_place_at_shadow(obj, self, 0xFFCA0000u, 0xFFC50000u);
    (void)sor2_anim_with_facing(obj, self, 0x40u);
    sor2_w16(obj + OBJ_STATE, THROWN_STATE);
    sor2_w16(obj + OBJ_BOX_66, 8u);
    sor2_w16(obj + OBJ_BOX_68, 8u);
    sor2_w16(obj + OBJ_BOX_6A, 8u);
    sor2_w16(obj + OBJ_ATTACK_Z, 0x10u);
    sor2_w32(obj + OBJ_SPEED_X, 0xFFF80000u);
    sor2_w32(obj + OBJ_SPEED_Y, 0x00004000u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w32(obj + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(obj + OBJ_SPEED_X)));
        sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 1u));
    }
    const uint32_t off = sor2_r32(obj + OBJ_OFFSET_X);
    sor2_w32(obj + OBJ_OFFSET_X, 0u);
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + off);
    sor2_w32(obj + OBJ_POS_X, sor2_r32(obj + OBJ_POS_X) + off);
    sor2_w8(obj + OBJ_TIMER_52, 0x3Cu);
    sor2_sound_request(THROW_SOUND);
}

/*
 * @routine $01BAD4
 *
 * State $20, a throw: the hit and held reactions first ($00541A,
 * $00552C; either taken ends the frame). On frame +$18 = 3 with +$16 = 1
 * it throws an object (throw_object). Then at the animation's end the
 * move is over (animation | 0, state 2, +$CE and +$D0 cleared); before
 * it, the attack's hit test ($004FB2, `d3`: the dispatcher's D3.B, which
 * the throw leaves). The dispatcher reads no register it leaves.
 */
void sor2_kind22_throw(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_16) == 1u && sor2_r16(self + OBJ_FRAME) == 3u) throw_object(self);
    if (last_frame(self)) {
        set_anim(self, 0x00u);
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w16(self + OBJ_CE, 0u);
        sor2_w16(self + OBJ_D0, 0u);
        return;
    }
    sor2_enemy_hit_test(self, d3);
}
