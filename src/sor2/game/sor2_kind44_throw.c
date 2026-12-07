/*
 * Enemy kind $2C (the state table at $01D58E), M2.2c: its state $1E, an
 * attack that throws an object. The enemy pass ($00DD8A) calls it
 * through the table (JSR (A0)) with the object in A2 and reads no
 * register or flag it leaves.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long */
    OBJ_ATTR = 0x0Au,      /* word: the sprite attributes */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0 of the animation */
    OBJ_LOOP = 0x16u,      /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended (a new object's: $1C) */
    OBJ_SHADOW_X = 0x20u,  /* long */
    OBJ_ATTACK_Z = 0x28u,  /* word */
    OBJ_SPEED_KEEP = 0x2Au, /* long */
    OBJ_FLAGS_32 = 0x32u,  /* byte */
    OBJ_OWNER = 0x34u,     /* long: the object that threw it */
    OBJ_TIMER_52 = 0x52u,  /* byte */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_WIDTH = 0x66u,     /* word */
    OBJ_68 = 0x68u,        /* word */
    OBJ_6A = 0x6Au,        /* word */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    THROWN_KIND = 0x2Cu,
    SOUND_THROW = 0x043Eu,
};

/*
 * @routine $01DF60
 *
 * Kind $2C, state $1E: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more). On frame 9 of loop 1 it throws: with a
 * free item object ($010F6C) it gets +$34 = self, kind $2C, self's
 * attributes +$0A & $9FFF, +$1E = $1C, +$32 bit 1; it is placed at
 * self's shadow offset ($FFEB0000, $FFCA0000) ($010FC8) with animation
 * $20 ($011004); state $20, +$66 = $10, +$68 = 2, +$6A = 8, +$28 = $14,
 * X speed $FFF00000 facing right (negated, and the animation facing
 * left, when self faces left); its X offset +$5A is moved into +$20 and
 * +$02; +$52 = $3C, and sound $043E. When the animation has ended the
 * object stands again: animation 0 with its facing, state 2, +$CE = +$D0
 * = 0.
 */
void sor2_kind44_throw(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + OBJ_LOOP) == 1u && sor2_r16(self + OBJ_FRAME) == 9u) {
        const sor2_slot_t s = sor2_take_item_slot();
        if (s.found) {
            const uint32_t obj = s.obj;
            sor2_w32(obj + OBJ_OWNER, self);
            sor2_w16(obj + OBJ_KIND, THROWN_KIND);
            sor2_w16(obj + OBJ_ATTR, (uint16_t)(sor2_r16(self + OBJ_ATTR) & 0x9FFFu));
            sor2_w8(obj + OBJ_FRAME_END, 0x1Cu);
            sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x02u));
            sor2_place_at_shadow(obj, self, 0xFFEB0000u, 0xFFCA0000u);
            (void)sor2_anim_with_facing(obj, self, 0x20u);
            sor2_w16(obj + OBJ_STATE, 0x20u);
            sor2_w16(obj + OBJ_WIDTH, 0x10u);
            sor2_w16(obj + OBJ_68, 2u);
            sor2_w16(obj + OBJ_6A, 8u);
            sor2_w16(obj + OBJ_ATTACK_Z, 0x14u);
            sor2_w32(obj + OBJ_SPEED_KEEP, 0xFFF00000u);
            sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
            if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) {
                sor2_w32(obj + OBJ_SPEED_KEEP, (uint32_t)(0u - sor2_r32(obj + OBJ_SPEED_KEEP)));
                sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 1u));
            }
            const uint32_t dx = sor2_r32(obj + OBJ_OFFSET_X);
            sor2_w32(obj + OBJ_OFFSET_X, 0u);
            sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(obj + OBJ_SHADOW_X) + dx);
            sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);
            sor2_w8(obj + OBJ_TIMER_52, 0x3Cu);
            sor2_sound_request(SOUND_THROW);
        }
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
}
