/*
 * Small object routines (M2.2b): an object placed at another's shadow,
 * its animation turned with the other's facing, and an item knocked off
 * the ground.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long */
    OBJ_Y = 0x06u,         /* long */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_VISIBLE = 0x1Eu,   /* byte */
    OBJ_SHADOW_X = 0x20u,  /* long; its high word the X */
    OBJ_SHADOW_Y = 0x24u,  /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* bit 6 */
    OBJ_FLAGS_49 = 0x49u,  /* bit 0: hit from the left; 2: hit; 7 */
    OBJ_OFFSET_X = 0x5Au,  /* long */
    OBJ_OFFSET_Y = 0x5Eu,  /* long */
    OBJ_FROM_X = 0x62u,    /* long */
    OBJ_TIMER_72 = 0x72u,  /* word */
    CAMERA_X = 0xFFFFFC22u, /* word: counts down as the camera moves right */
    ITEM_SOUNDS = 0x010C76u, /* per kind / 2 - $30: the sound request when knocked off */
};

/*
 * @routine $010FC8
 *
 * Place the object `obj` (A0) at the shadow of `self` (A2): its shadow
 * (+$20, +$24, longs) and position (+$02, +$06) become self's shadow, its
 * offsets +$5A and +$5E become `dx` (D0) and `dy` (D1), its animation
 * +$0E faces right (bit 0 clear); when self faces left (+$0F bit 0), +$5A
 * is negated and the animation faces left. Its callers ($0142AE and
 * others) read none of the registers it leaves (it changes none).
 */
void sor2_place_at_shadow(uint32_t obj, uint32_t self, uint32_t dx, uint32_t dy) {
    sor2_w32(obj + OBJ_SHADOW_X, sor2_r32(self + OBJ_SHADOW_X));
    sor2_w32(obj + OBJ_SHADOW_Y, sor2_r32(self + OBJ_SHADOW_Y));
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_SHADOW_X));
    sor2_w32(obj + OBJ_Y, sor2_r32(obj + OBJ_SHADOW_Y));
    sor2_w32(obj + OBJ_OFFSET_X, dx);
    sor2_w32(obj + OBJ_OFFSET_Y, dy);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) return;
    sor2_w32(obj + OBJ_OFFSET_X, 0u - sor2_r32(obj + OBJ_OFFSET_X));
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 0x01u));
}

/*
 * @routine $011004
 *
 * Give the object `obj` (A0) the animation `anim` (D0.W), plus 1 (facing
 * left) when `self` (A2) faces left (+$0F bit 0). Returns D0.W as the
 * original leaves it: that animation with bit 0 clear. Its callers
 * ($0142B4 and others) mostly set D0 again; the value is returned for
 * those that do not.
 */
uint16_t sor2_anim_with_facing(uint32_t obj, uint32_t self, uint16_t anim) {
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) anim = (uint16_t)(anim + 1u);
    sor2_w16(obj + OBJ_ANIM, anim);
    return (uint16_t)(anim & 0xFFFEu);
}

/*
 * @routine $010C28
 *
 * An item `self` (A2) on the ground, from the item pass's handler tables
 * ($010AF0). When its shadow X +$20 plus the camera $FFFC22 is left of
 * -$20 (signed), it leaves play (+$00, +$49 and +$1E cleared). Otherwise,
 * when it was hit (+$49 bit 2, cleared here), it is knocked off: state 4,
 * animation 2 with its facing bit, +$49 bit 7 and +$32 bit 6 cleared,
 * +$72 = $28, +$62 = its shadow X (long), a Z speed of -2 and an X speed
 * of 1 (-1 when hit from the left, +$49 bit 0), and the sound request
 * for its kind (the word at $010C76 + (+$0C & $FFFE) - $30). Its caller
 * $010AF0 reads none of the registers it leaves.
 */
void sor2_item_on_ground(uint32_t self) {
    const uint16_t x = (uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_SHADOW_X));
    if ((int16_t)x < -0x20) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w8(self + OBJ_VISIBLE, 0u);
        return;
    }
    const uint8_t flags = sor2_r8(self + OBJ_FLAGS_49);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(flags & ~0x04u));
    if ((flags & 0x04u) == 0u) return;
    sor2_w16(self + OBJ_STATE, 4u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | 0x02u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(sor2_r8(self + OBJ_FLAGS_32) & ~0x40u));
    sor2_w16(self + OBJ_TIMER_72, 0x28u);
    sor2_w32(self + OBJ_FROM_X, sor2_r32(self + OBJ_SHADOW_X));
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFE0000u);
    sor2_w32(self + OBJ_SPEED_X, 0x00010000u);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x01u) != 0u) {
        sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
    }
    const uint16_t kind = (uint16_t)(sor2_r16(self + OBJ_KIND) & 0xFFFEu);
    sor2_sound_request(sor2_be16(sor2_data((uint32_t)((int32_t)ITEM_SOUNDS + (int16_t)kind), 2u)));
}
