/*
 * Kind $16 (state table $01A976, also kinds $34 and $36; M2.2c): an enemy
 * holding a player, and an object of the kind thrown through the air.
 * The enemy dispatcher's tail $00DD9E (enemies) and the item pass $010AF0
 * (items) call these through the table with the object in A2; neither
 * reads a register or flag a handler leaves.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_MOVE_Y = 0x44u,    /* long */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7: thrown */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4 held, 5 holding, 7 in play */
    OBJ_FREEZE = 0x4Au,    /* byte: set by $004B92 on a hit */
    OBJ_BOUNCES = 0x52u,   /* byte */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_72 = 0x72u,        /* word */
    OBJ_HOLDING = 0x86u,   /* long: the object held */
    OBJ_CE = 0xCEu,        /* word */
    OBJ_D0 = 0xD0u,        /* word: the hold's count */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0 */
    SOUND_THROW = 0x0210u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
/* Clear `bits` at addr; true when any was set (BCLR's Z clear). */
static bool test_clear8(uint32_t addr, uint8_t bits) {
    const uint8_t v = sor2_r8(addr);
    sor2_w8(addr, (uint8_t)(v & ~bits));
    return (v & bits) != 0u;
}
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

/*
 * @routine $01BA28
 *
 * Kind $16 holding a player: animation | $30, and the count +$D0 goes
 * down by 1. At 0, with self still holding (+$49 bit 5, cleared here)
 * and the held object +$86 still held (its +$49 bit 4, cleared here), it
 * throws: +$DE bit 0 set, +$49 bit 7 cleared, the held object's +$48 bit
 * 7 set and +$49 bit 7 cleared, state $1E, sound $0210. Otherwise it lets
 * go: +$49 bit 7 set and bits 4 and 5 cleared, +$CE and +$D0 cleared,
 * animation | 0, state 2.
 */
void sor2_kind22_hold(uint32_t self) {
    set_anim(self, 0x30u);
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_D0) - 1u);
    sor2_w16(self + OBJ_D0, count);
    if (count != 0u) return;
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    if (test_clear8(self + OBJ_FLAGS_49, 0x20u) && test_clear8(held + OBJ_FLAGS_49, 0x10u)) {
        or8(self + OBJ_FLAGS_DE, 0x01u);
        (void)test_clear8(self + OBJ_FLAGS_49, 0x80u);
        or8(held + OBJ_FLAGS_48, 0x80u);
        (void)test_clear8(held + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x1Eu);
        sor2_sound_request(SOUND_THROW);
        return;
    }
    or8(self + OBJ_FLAGS_49, 0x80u);
    (void)test_clear8(self + OBJ_FLAGS_49, 0x10u);
    (void)test_clear8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $01BBD0
 *
 * A kind $16 object thrown: +$4A cleared and the thrown hit test
 * ($004B92); when that hit something (+$4A set) it leaves play (state 0,
 * +$49 and +$1E cleared). Otherwise +$40 = X speed +$2A and height +=
 * Y speed. Still in the air (height negative), the count +$52 goes down:
 * at 0 it stops (+$40, +$44 and height cleared, state $26, animation |
 * $22); else $00EDDC moves it and, when that clamped X (a wall, D5.B),
 * it drops. Landed or dropping: state $28, animation | $22, +$49 bit 7
 * cleared, +$72 = $14.
 */
void sor2_kind22_thrown(uint32_t self) {
    sor2_w8(self + OBJ_FREEZE, 0u);
    sor2_thrown_hit_test(self);
    if (sor2_r8(self + OBJ_FREEZE) != 0u) {
        sor2_w16(self + OBJ_STATE, 0u);
        sor2_w8(self + OBJ_FLAGS_49, 0u);
        sor2_w8(self + OBJ_FLAGS_1E, 0u);
        return;
    }
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((int32_t)h < 0) {
        const uint8_t left = (uint8_t)(sor2_r8(self + OBJ_BOUNCES) - 1u);
        sor2_w8(self + OBJ_BOUNCES, left);
        if (left == 0u) {
            sor2_w32(self + OBJ_MOVE_X, 0u);
            sor2_w32(self + OBJ_MOVE_Y, 0u);
            sor2_w32(self + OBJ_HEIGHT, 0u);
            sor2_w16(self + OBJ_STATE, 0x26u);
            set_anim(self, 0x22u);
            return;
        }
        if (sor2_move_in_area(self).clamped == 0u) return;
    }
    sor2_w16(self + OBJ_STATE, 0x28u);
    set_anim(self, 0x22u);
    (void)test_clear8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_72, 0x14u);
}
