/*
 * Objects linked through +$34 (M2.2b).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 4: knocked off */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: linked */
    OBJ_LINKED = 0x34u,    /* long: the linked object */
};

/*
 * @routine $011BA2
 *
 * When `self` (A2) has bit 0 of +$32 set, clear it and knock off the
 * object at +$34: its +$1E bit 4 set and +$32 bit 0 cleared, state +$00 =
 * 4, animation +$0E = $14, Y speed +$2E = $FFFD0000 and X speed +$2A =
 * $00010000, negated (and +$0F bit 0 set) when self faces left. Its
 * callers read no register or flag it leaves.
 */
void sor2_knock_off_linked(uint32_t self) {
    const uint8_t flags = sor2_r8(self + OBJ_FLAGS_32);
    sor2_w8(self + OBJ_FLAGS_32, (uint8_t)(flags & ~0x01u));
    if ((flags & 0x01u) == 0u) {
        return;
    }
    const uint32_t other = sor2_r32(self + OBJ_LINKED);
    sor2_w8(other + OBJ_FLAGS_1E, (uint8_t)(sor2_r8(other + OBJ_FLAGS_1E) | 0x10u));
    sor2_w8(other + OBJ_FLAGS_32, (uint8_t)(sor2_r8(other + OBJ_FLAGS_32) & ~0x01u));
    sor2_w16(other + OBJ_STATE, 4u);
    sor2_w32(other + OBJ_SPEED_Y, 0xFFFD0000u);
    sor2_w16(other + OBJ_ANIM, 0x14u);
    sor2_w32(other + OBJ_SPEED_X, 0x00010000u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
        return;
    }
    sor2_w32(other + OBJ_SPEED_X, 0u - sor2_r32(other + OBJ_SPEED_X));
    sor2_w8(other + OBJ_FACING, (uint8_t)(sor2_r8(other + OBJ_FACING) | 0x01u));
}
