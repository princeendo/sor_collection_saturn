/*
 * Enemies taking items to hold (M2.2c, Stage 2 on): a new knife or pipe
 * from a free item object, and picking one up from the ground.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_TILE = 0x0Au,     /* word: the picture */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word */
    OBJ_VISIBLE = 0x1Eu,  /* byte */
    OBJ_SHADOW_X = 0x20u, /* long */
    OBJ_SHADOW_Y = 0x24u, /* long */
    OBJ_HEIGHT = 0x28u,   /* word */
    OBJ_FLAGS_32 = 0x32u, /* byte; bit 0: +$34 holds a linked object */
    OBJ_LINKED = 0x34u,   /* long */
    OBJ_HELD = 0x38u,     /* word: the kind of the item held */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    OBJ_SPEED_Z = 0x5Au,  /* long */
    OBJ_Z = 0x5Eu,        /* long */
    OBJ_BOX_66 = 0x66u,   /* word */
    OBJ_BOX_68 = 0x68u,   /* word */
    OBJ_BOX_6A = 0x6Au,   /* word */
    OBJ_TIMER_72 = 0x72u, /* word */
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* A free item object ($010F6C) linked both ways with `self`, which holds
 * kind `kind`: +$34 each way, +$32 bit 0 on self, +$38 = kind, the item's
 * kind and picture `tile`. Not found: 0 (an item slot is never 0). */
static uint32_t take(uint32_t self, uint16_t kind, uint16_t tile) {
    const sor2_slot_t slot = sor2_take_item_slot();
    if (!slot.found) return 0u;
    const uint32_t obj = slot.obj;
    sor2_w32(self + OBJ_LINKED, obj);
    set8(self + OBJ_FLAGS_32, 0x01u);
    sor2_w16(self + OBJ_HELD, kind);
    sor2_w32(obj + OBJ_LINKED, self);
    sor2_w16(obj + OBJ_KIND, kind);
    sor2_w16(obj + OBJ_TILE, tile);
    return obj;
}

/*
 * @routine $01C4EC
 *
 * `self` (A2) takes a knife: a free item object ($010F6C; none: nothing
 * happens) linked both ways, kind $3E, picture $022E, +$49 = $80, +$1E =
 * $1C, at self's shadow ($010FC8) facing as self ($011004), state 2,
 * +$66 = $18, +$68 and +$6A 8, bits 7 and 0 of +$32, +$72 3 and height
 * +$28 $18. Its caller ($01C338) reads no register or flag it leaves.
 */
void sor2_enemy_take_knife(uint32_t self) {
    const uint32_t obj = take(self, 0x003Eu, 0x022Eu);
    if (obj == 0u) return;
    sor2_w8(obj + OBJ_FLAGS_49, 0x80u);
    sor2_w8(obj + OBJ_VISIBLE, 0x1Cu);
    sor2_place_at_shadow(obj, self, 0u, 0u);
    (void)sor2_anim_with_facing(obj, self, 0u);
    sor2_w16(obj + OBJ_STATE, 0x0002u);
    sor2_w16(obj + OBJ_BOX_66, 0x0018u);
    sor2_w16(obj + OBJ_BOX_68, 0x0008u);
    sor2_w16(obj + OBJ_BOX_6A, 0x0008u);
    set8(obj + OBJ_FLAGS_32, 0x80u);
    set8(obj + OBJ_FLAGS_32, 0x01u);
    sor2_w16(obj + OBJ_TIMER_72, 0x0003u);
    sor2_w16(obj + OBJ_HEIGHT, 0x0018u);
}

/*
 * @routine $01C566
 *
 * `self` (A2) takes a pipe: as $01C4EC with kind $46, picture $024A,
 * +$49 = 0, state $0E, +$66, +$68 and +$6A 8 and only bit 0 of +$32 set.
 * Its caller ($01C3E0) reads no register or flag it leaves.
 */
void sor2_enemy_take_pipe(uint32_t self) {
    const uint32_t obj = take(self, 0x0046u, 0x024Au);
    if (obj == 0u) return;
    sor2_w8(obj + OBJ_FLAGS_49, 0u);
    sor2_w8(obj + OBJ_VISIBLE, 0x1Cu);
    sor2_place_at_shadow(obj, self, 0u, 0u);
    (void)sor2_anim_with_facing(obj, self, 0u);
    sor2_w16(obj + OBJ_STATE, 0x000Eu);
    sor2_w16(obj + OBJ_BOX_66, 0x0008u);
    sor2_w16(obj + OBJ_BOX_68, 0x0008u);
    sor2_w16(obj + OBJ_BOX_6A, 0x0008u);
    set8(obj + OBJ_FLAGS_32, 0x01u);
}

/*
 * @routine $00F7AC
 *
 * `self` (A2) picks up the item `item` (A3). An item it held (+$32 bit 0,
 * the object +$34) is dropped where the new one lay: its +$32 bit 0
 * cleared, shadow position +$20/+$24 the new item's, +$5E and +$5A
 * cleared, state 8, animation 4. Then self and the item are linked both
 * ways (+$34, +$32 bit 0 on both), self's +$38 = the item's kind +$0C,
 * the item's state 2 and its +$32 bit 1 cleared. Its callers ($0148D6,
 * $014A0C, $01AF8A, $01C84E) read no register it leaves.
 */
void sor2_enemy_pick_up_item(uint32_t self, uint32_t item) {
    const uint8_t had = sor2_r8(self + OBJ_FLAGS_32);
    set8(self + OBJ_FLAGS_32, 0x01u);
    if ((had & 0x01u) != 0u) {
        const uint32_t old = sor2_r32(self + OBJ_LINKED);
        clr8(old + OBJ_FLAGS_32, 0x01u);
        sor2_w32(old + OBJ_SHADOW_X, sor2_r32(item + OBJ_SHADOW_X));
        sor2_w32(old + OBJ_SHADOW_Y, sor2_r32(item + OBJ_SHADOW_Y));
        sor2_w32(old + OBJ_Z, 0u);
        sor2_w32(old + OBJ_SPEED_Z, 0u);
        sor2_w16(old + OBJ_STATE, 0x0008u);
        sor2_w16(old + OBJ_ANIM, 0x0004u);
    }
    set8(item + OBJ_FLAGS_32, 0x01u);
    sor2_w16(self + OBJ_HELD, sor2_r16(item + OBJ_KIND));
    sor2_w32(item + OBJ_LINKED, self);
    sor2_w32(self + OBJ_LINKED, item);
    sor2_w16(item + OBJ_STATE, 0x0002u);
    clr8(item + OBJ_FLAGS_32, 0x02u);
}
