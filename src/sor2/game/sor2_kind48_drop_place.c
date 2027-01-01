/*
 * SoR2 native game logic: kind $30 (table $01E674) placing the object it
 * drops (Japan only, M2.3-jp-throw).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_SCREEN_X = 0x02u, /* long */
    OBJ_SCREEN_Y = 0x06u, /* long */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left (the low byte is +$0F) */
    OBJ_ANIM_LO = 0x0Fu,  /* byte */
    OBJ_X = 0x20u,        /* long */
    OBJ_Y = 0x24u,        /* long */
    OBJ_OFFSET_X = 0x5Au, /* long */
    OBJ_HEIGHT = 0x5Eu,   /* long */
};

/*
 * @routine $01EE56
 *
 * Put `obj` (A0) at `self`'s (A2) position: +$20, +$24 and the drawn
 * position +$02, +$06. The X offset +$5A = `dx` (D0), the height +$5E =
 * `height` (D1), the animation `anim` (D2.W); when self faces left `dx`
 * is negated and bit 0 of `anim` set. Its caller ($01EE28) reads no
 * register it leaves.
 */
void sor2_kind48_drop_place(uint32_t obj, uint32_t self, uint32_t dx, uint32_t height, uint16_t anim) {
    sor2_w32(obj + OBJ_X, sor2_r32(self + OBJ_X));
    sor2_w32(obj + OBJ_Y, sor2_r32(self + OBJ_Y));
    sor2_w32(obj + OBJ_SCREEN_X, sor2_r32(obj + OBJ_X));
    sor2_w32(obj + OBJ_SCREEN_Y, sor2_r32(obj + OBJ_Y));
    if ((sor2_r8(self + OBJ_ANIM_LO) & 1u) != 0u) {
        dx = 0u - dx;
        anim |= 1u;
    }
    sor2_w32(obj + OBJ_OFFSET_X, dx);
    sor2_w32(obj + OBJ_HEIGHT, height);
    sor2_w16(obj + OBJ_ANIM, anim);
}
