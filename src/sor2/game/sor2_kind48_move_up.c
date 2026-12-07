/*
 * SoR2 native game logic: enemy kind $30 (table $01E674) moving itself
 * into the first enemy object (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_SCREEN_Y = 0x06u,  /* long */
    OBJ_TAG = 0x0Au,       /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_STEP = 0x16u, /* word */
    OBJ_FRAME = 0x18u,     /* word */
    OBJ_SLOT_CMD = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_Y = 0x24u,         /* long: depth, 16.16 */
    OBJ_FLAGS_49 = 0x49u,  /* byte */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_C4 = 0xC4u,        /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte: bit 4, no move by speed this frame */
    ENEMY_FIRST = 0xFFFFF100u,
    OBJ_WORDS = 0x80u,     /* an object is $100 bytes */
    NEW_SLOT_CMD = 0x9Cu,
    NEW_Y_STEP = 0x00100000u,
    NEW_TAG = 0x0550u,
    NEW_STATE = 0x22u,
    NEW_ANIM = 0x04u,
};

/*
 * @routine $01ED60
 *
 * State $1E of kind $30 (table $01E674). With +$C4 = 0 on animation step
 * 1 frame 3 it throws (the code at $01EDE4, which calls $01EE12): no
 * route runs that, so it stops at sor2_outside_slice. Otherwise, until
 * the animation's end (bit 0 of +$1E) it stays put (bit 4 of +$DE); at
 * the end its 256 bytes are copied to the first enemy object $FFF100,
 * which then gets +$1E = $9C, height 0, Y +$24 + $00100000 and screen Y
 * +$06 the same, bit 4 of +$DE cleared, +$0A = $0550, state $22 and
 * animation 4 (keeping the facing bit); then `self`'s state, +$49 and
 * +$1E are cleared (when self is $FFF100 that is the same object). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind48_move_up(uint32_t self) {
    if (sor2_r16(self + OBJ_C4) == 0u && sor2_r16(self + OBJ_ANIM_STEP) == 1u && sor2_r16(self + OBJ_FRAME) == 3u) {
        sor2_outside_slice(0x01EE12u);
        return;
    }
    if ((sor2_r8(self + OBJ_SLOT_CMD) & 0x01u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
        return;
    }
    const uint32_t obj = ENEMY_FIRST;
    for (uint32_t i = 0u; i < OBJ_WORDS; i++) sor2_w16(obj + i * 2u, sor2_r16(self + i * 2u));
    sor2_w8(obj + OBJ_SLOT_CMD, NEW_SLOT_CMD);
    sor2_w32(obj + OBJ_HEIGHT, 0u);
    sor2_w32(obj + OBJ_Y, sor2_r32(obj + OBJ_Y) + NEW_Y_STEP);
    sor2_w32(obj + OBJ_SCREEN_Y, sor2_r32(obj + OBJ_Y));
    sor2_w8(obj + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(obj + OBJ_FLAGS_DE) & ~0x10u));
    sor2_w16(obj + OBJ_TAG, NEW_TAG);
    sor2_w16(obj + OBJ_STATE, NEW_STATE);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | NEW_ANIM));
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_SLOT_CMD, 0u);
}
