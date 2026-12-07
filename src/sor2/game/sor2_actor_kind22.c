/*
 * Enemy kinds $16, $34 and $36 (table $01A976; M2.2c, Stage 3 on): the
 * item they hold, a leap, and the fall after a jump.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte; bit 0 */
    OBJ_ANIM_TIME = 0x16u, /* word */
    OBJ_FRAME = 0x18u,    /* word */
    OBJ_VISIBLE = 0x1Eu,  /* byte; bit 0: the animation ended */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_SPEED_Z = 0x2Eu,  /* long */
    OBJ_FLAGS_32 = 0x32u, /* byte */
    OBJ_MOVE_X = 0x40u,   /* long */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_HIT_STOP = 0x4Au, /* byte */
    OBJ_Z = 0x5Eu,        /* long */
    OBJ_BOX_66 = 0x66u,   /* word */
    OBJ_BOX_68 = 0x68u,   /* word */
    OBJ_BOX_6A = 0x6Au,   /* word */
    OBJ_TIMER_72 = 0x72u, /* word */
    OBJ_ACCEL_X = 0xAAu,  /* long */
    GRAVITY = 0x00004000u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

/*
 * @routine $01ACD8
 *
 * Set up the item `obj` (A0) that `self` (A2) has taken to hold: +$49 =
 * $80, +$1E = $1C, placed at self's shadow with no offset ($010FC8),
 * animation 0 facing as self ($011004), state 2, +$66, +$68 and +$6A 8,
 * bits 7 and 0 of +$32 set and +$72 3 ($01429E without the height). Its
 * callers ($01AC88, $01ACC0) read A0, which it keeps, and nothing else.
 */
void sor2_kind22_hold_item(uint32_t obj, uint32_t self) {
    sor2_w8(obj + OBJ_FLAGS_49, 0x80u);
    sor2_w8(obj + OBJ_VISIBLE, 0x1Cu);
    sor2_place_at_shadow(obj, self, 0u, 0u);
    (void)sor2_anim_with_facing(obj, self, 0u);
    sor2_w16(obj + OBJ_STATE, 0x0002u);
    sor2_w16(obj + OBJ_BOX_66, 0x0008u);
    sor2_w16(obj + OBJ_BOX_68, 0x0008u);
    sor2_w16(obj + OBJ_BOX_6A, 0x0008u);
    sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x80u));
    sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x01u));
    sor2_w16(obj + OBJ_TIMER_72, 0x0003u);
}

/*
 * @routine $01BCE6
 *
 * A state of these kinds: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). When the animation has ended (+$1E bit
 * 0), `self` (A2) leaps: state $2C, animation $20, height +$5E 0, X
 * speed +$2A $00030000 (negated when facing right, +$0F bit 0 clear) and
 * Z speed +$2E $FFF90000. The dispatcher reads no register it leaves.
 */
void sor2_kind22_leap(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_VISIBLE) & 0x01u) == 0u) return;
    sor2_w16(self + OBJ_STATE, 0x002Cu);
    set_anim(self, 0x0020u);
    sor2_w32(self + OBJ_Z, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0x00030000u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFF90000u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
}

/*
 * @routine $01C004
 *
 * A state of these kinds, in the air: the hit reaction first ($00541A;
 * taken: nothing more). While the hit-stop byte +$4A is not 0 it counts
 * down and nothing else happens. Otherwise +$40 takes the X speed +$2A,
 * which then gains +$AA; the height +$5E gains the Z speed +$2E, which
 * gains $4000. While the height is negative (in the air) it attacks
 * ($004FB2, with the dispatcher's D3.B `d3`) and requests sound $0420 at
 * frame 4 when +$16 is 1. Landed: +$40 and +$5E cleared, animation $1C,
 * state $3E. The dispatcher reads no register it leaves.
 */
void sor2_kind22_fall(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint8_t stop = sor2_r8(self + OBJ_HIT_STOP);
    if (stop != 0u) {
        sor2_w8(self + OBJ_HIT_STOP, (uint8_t)(stop - 1u));
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + sor2_r32(self + OBJ_ACCEL_X));
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_SPEED_Z, vz + GRAVITY);
    const uint32_t z = sor2_r32(self + OBJ_Z) + vz;
    sor2_w32(self + OBJ_Z, z);
    if ((z & 0x80000000u) != 0u) {
        sor2_enemy_hit_test(self, d3);
        if (sor2_r16(self + OBJ_ANIM_TIME) == 1u && sor2_r16(self + OBJ_FRAME) == 4u) sor2_sound_request(0x0420u);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, 0u);
    sor2_w32(self + OBJ_Z, 0u);
    set_anim(self, 0x001Cu);
    sor2_w16(self + OBJ_STATE, 0x003Eu);
}

static void copy_body(uint32_t dst, uint32_t src, bool bare);

/*
 * @routine $01B27A
 *
 * Make `dst` (A0) a copy of `src` (A2), its 128 words, as a thrown body:
 * state $36, animation $4A (the facing kept), +$DE bit 0 set, +$50 less
 * 2, the X word +$20 of src at +$4C and +$AE and its Y word +$24 at +$A4
 * and +$9C. A0 and A2 are as they came; its callers ($01B23C, $01B250)
 * read neither D0, D1 nor D2, which it changes.
 */
void sor2_kind22_copy_body(uint32_t dst, uint32_t src) { copy_body(dst, src, false); }

/*
 * @routine $01B9D8
 *
 * As $01B27A, and the copy's +$32 bit 0 (holding an item) cleared after
 * its +$DE bit 0 is set. $01B648 is the same code. Its callers ($01B9A8,
 * $01B9BC) read neither D0, D1 nor D2.
 */
void sor2_kind22_copy_body_bare(uint32_t dst, uint32_t src) { copy_body(dst, src, true); }

/*
 * @routine $01B648
 *
 * The same code as $01B9D8. Its callers ($01B618, $01B62C) read neither
 * D0, D1 nor D2.
 */
void sor2_kind22_copy_body_bare2(uint32_t dst, uint32_t src) { copy_body(dst, src, true); }

/* $01B27A's body; `bare`: $01B9D8's +$32 bit 0 cleared. */
static void copy_body(uint32_t dst, uint32_t src, bool bare) {
    for (unsigned i = 0; i < 0x80u; i++) sor2_w16(dst + 2u * i, sor2_r16(src + 2u * i));
    sor2_w16(dst + OBJ_STATE, 0x0036u);
    set_anim(dst, 0x004Au);
    sor2_w8(dst + 0xDEu, (uint8_t)(sor2_r8(dst + 0xDEu) | 0x01u));
    if (bare) sor2_w8(dst + OBJ_FLAGS_32, (uint8_t)(sor2_r8(dst + OBJ_FLAGS_32) & ~0x01u));
    sor2_w16(dst + 0x50u, (uint16_t)(sor2_r16(dst + 0x50u) - 2u));
    const uint16_t x = sor2_r16(src + 0x20u);
    sor2_w16(dst + 0x4Cu, x);
    sor2_w16(dst + 0xAEu, x);
    const uint16_t y = sor2_r16(src + 0x24u);
    sor2_w16(dst + 0xA4u, y);
    sor2_w16(dst + 0x9Cu, y);
}
