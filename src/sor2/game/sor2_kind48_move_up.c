/*
 * SoR2 native game logic: enemy kind $30 (table $01E674) moving itself
 * into the first enemy object (M2.2c; its throw in Japan M2.3-jp-throw).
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
    OBJ_TOUCHES = 0x3Au,   /* word: the thrown object's ground touches left */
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
    DROP_X = 0x00200000u,
    DROP_HEIGHT = 0xFFAD0000u,
    DROP_ANIM = 0x3Au,
    DROP_STATE = 0x20u,
    DROP_SPEED = 0x00020000u, /* both speeds */
};

/*
 * @routine $01ED60
 *
 * State $1E of kind $30 (table $01E674). With +$C4 = 0 (a Japanese
 * console, $01E70A) on animation step 1 frame 3 it throws an object
 * ($01EDE4, $01EE12) and sets its +$3A, the ground touches left, to 1: no
 * bounce. The original writes that to $010F6C's A0 even when it found no
 * free object. Then, until
 * the animation's end (bit 0 of +$1E) it stays put (bit 4 of +$DE); at
 * the end its 256 bytes are copied to the first enemy object $FFF100,
 * which then gets +$1E = $9C, height 0, Y +$24 + $00100000 and screen Y
 * +$06 the same, bit 4 of +$DE cleared, +$0A = $0550, state $22 and
 * animation 4 (keeping the facing bit); then `self`'s state, +$49 and
 * +$1E are cleared (when self is $FFF100 that is the same object). `d3` is
 * the D3.B it gets; it returns the one it leaves ($20 after a throw), which
 * the enemy pass gives the next handler while bit 4 of +$DE is set.
 */
uint8_t sor2_kind48_move_up_d3(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_C4) == 0u && sor2_r16(self + OBJ_ANIM_STEP) == 1u && sor2_r16(self + OBJ_FRAME) == 3u) {
        const sor2_slot_t s =
            sor2_kind48_drop(self, DROP_X, DROP_HEIGHT, DROP_ANIM, DROP_STATE, DROP_SPEED, DROP_SPEED);
        sor2_w16(s.obj + OBJ_TOUCHES, 1u);
        d3 = DROP_STATE;
    }
    if ((sor2_r8(self + OBJ_SLOT_CMD) & 0x01u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
        return d3;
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
    return d3;
}
