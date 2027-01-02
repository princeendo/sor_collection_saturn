/*
 * SoR2 native game logic: kind $30 (table $01E674) dropping an object
 * before it gets up (Japan only, M2.3-jp-throw).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,   /* word */
    OBJ_TILES = 0x0Au,   /* word */
    OBJ_KIND = 0x0Cu,    /* word */
    OBJ_10 = 0x10u,      /* word */
    OBJ_1E = 0x1Eu,      /* byte */
    OBJ_SPEED_X = 0x2Au, /* long */
    OBJ_SPEED_Y = 0x2Eu, /* long */
    OBJ_PUSH_X = 0x40u,  /* long */
    OBJ_PUSH_Y = 0x44u,  /* long */
    OBJ_FLAGS_48 = 0x48u, /* byte */
    OBJ_FLAGS_49 = 0x49u, /* byte */
    KIND = 0x30u,
};

/*
 * @routine $01EE12
 *
 * Drop an object of kind $30 from `self` (A2): a free item object
 * ($010F6C; none, nothing) gets `state` (D3.W), the speeds +$2A =
 * `speed_x` (D4) and +$2E = `speed_y` (D5), its place ($01EE56, with `dx`
 * (D0), `height` (D1) and `anim` (D2.W)), self's tiles +$0A, +$10 = $FFFF,
 * +$1E = $1C, and +$48, +$49, +$40 and +$44 cleared. Returns the item slot
 * ($010F6C's A0), which its caller ($01EE04) writes to even when none is
 * free.
 */
sor2_slot_t sor2_kind48_drop(uint32_t self, uint32_t dx, uint32_t height, uint16_t anim, uint16_t state,
                             uint32_t speed_x, uint32_t speed_y) {
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return s;
    sor2_w16(s.obj + OBJ_STATE, state);
    sor2_w32(s.obj + OBJ_SPEED_X, speed_x);
    sor2_w32(s.obj + OBJ_SPEED_Y, speed_y);
    sor2_kind48_drop_place(s.obj, self, dx, height, anim);
    sor2_w16(s.obj + OBJ_KIND, KIND);
    sor2_w16(s.obj + OBJ_TILES, sor2_r16(self + OBJ_TILES));
    sor2_w16(s.obj + OBJ_10, 0xFFFFu);
    sor2_w8(s.obj + OBJ_1E, 0x1Cu);
    sor2_w8(s.obj + OBJ_FLAGS_49, 0u);
    sor2_w8(s.obj + OBJ_FLAGS_48, 0u);
    sor2_w32(s.obj + OBJ_PUSH_X, 0u);
    sor2_w32(s.obj + OBJ_PUSH_Y, 0u);
    return s;
}
