/*
 * Enemy kinds $16, $34 and $36 (M2.2c): the item a throw of theirs
 * launches ($01BE08's frames, which set the item's speeds first).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_SCREEN_X = 0x02u, /* long */
    OBJ_TAG = 0x0Au,      /* word: the picture */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* bit 0 */
    OBJ_FLAGS_1E = 0x1Eu, /* byte */
    OBJ_X = 0x20u,        /* long */
    OBJ_HEIGHT_28 = 0x28u, /* word */
    OBJ_SPEED_X = 0x2Au,  /* long */
    OBJ_FLAGS_32 = 0x32u, /* bit 1 */
    OBJ_OWNER = 0x34u,    /* long: who threw it */
    OBJ_TIMER_52 = 0x52u, /* byte */
    OBJ_OFFSET_X = 0x5Au, /* long */
    OBJ_OFFSET_Y = 0x5Eu, /* long: the height above the shadow */
    OBJ_BOX_66 = 0x66u,   /* word */
    OBJ_BOX_68 = 0x68u,   /* word */
    OBJ_BOX_6A = 0x6Au,   /* word */
    ITEM_KIND = 0x16u,
    ITEM_STATE = 0x22u,
    ITEM_ANIM = 0x40u,
};

/*
 * @routine $01BEF8
 *
 * Launch the item `obj` (A0) that `self` (A2) throws: owner +$34 = self,
 * kind $16, picture self's +$0A & $9FFF, +$1E = $1C, +$32 bit 1 set; at
 * self's shadow offset by X $FFE00000 and Y $FFE80000 + self's height
 * +$5E ($010FC8), animation $40 facing as self ($011004), state $22,
 * boxes +$66, +$68 and +$6A 8, +$28 = $10; facing right with bit 0 of
 * its animation clear, or, when self faces left (+$0F bit 0), its X speed
 * +$2A negated and bit 0 set; then its X offset +$5A moves into X +$20 and
 * the screen X +$02, and +$52 = $3C. Its callers ($01BE92, $01BEC8,
 * $01BEF0 in $01BE08) read no register it leaves.
 */
void sor2_kind16_launch_item(uint32_t obj, uint32_t self) {
    sor2_w32(obj + OBJ_OWNER, self);
    sor2_w16(obj + OBJ_KIND, ITEM_KIND);
    sor2_w16(obj + OBJ_TAG, (uint16_t)(sor2_r16(self + OBJ_TAG) & 0x9FFFu));
    sor2_w8(obj + OBJ_FLAGS_1E, 0x1Cu);
    sor2_w8(obj + OBJ_FLAGS_32, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_32) | 0x02u));
    sor2_place_at_shadow(obj, self, 0xFFE00000u, 0xFFE80000u + sor2_r32(self + OBJ_OFFSET_Y));
    (void)sor2_anim_with_facing(obj, self, ITEM_ANIM);
    sor2_w16(obj + OBJ_STATE, ITEM_STATE);
    sor2_w16(obj + OBJ_BOX_66, 8u);
    sor2_w16(obj + OBJ_BOX_68, 8u);
    sor2_w16(obj + OBJ_BOX_6A, 8u);
    sor2_w16(obj + OBJ_HEIGHT_28, 0x10u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 0xFFFEu));
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
        sor2_w32(obj + OBJ_SPEED_X, (uint32_t)(0u - sor2_r32(obj + OBJ_SPEED_X)));
        sor2_w16(obj + OBJ_ANIM, (uint16_t)(sor2_r16(obj + OBJ_ANIM) | 1u));
    }
    const uint32_t dx = sor2_r32(obj + OBJ_OFFSET_X);
    sor2_w32(obj + OBJ_OFFSET_X, 0u);
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);
    sor2_w32(obj + OBJ_SCREEN_X, sor2_r32(obj + OBJ_SCREEN_X) + dx);
    sor2_w8(obj + OBJ_TIMER_52, 0x3Cu);
}
