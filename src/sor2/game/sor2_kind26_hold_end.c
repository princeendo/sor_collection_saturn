/*
 * Enemy kind $26 (table $012948): the end of its hold on a player
 * (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_10 = 0x10u,        /* word */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7 */
    OBJ_FLAGS_49 = 0x49u,  /* bit 4: held; 5: holding; 7 */
    OBJ_HOLDING = 0x86u,   /* long: the object held */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word: frames left */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0 */
    SOUND_THROW = 0x022Eu,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/*
 * @routine $0138F6
 *
 * +$D0 counts down; at 0: +$10 = $FFFF, the animation $44 (facing kept)
 * and, with A0 the object held (+$86), bit 5 of its own +$49 and bit 4
 * of A0's +$49 cleared. Both were set: it throws A0 (bit 0 of +$DE set,
 * bit 7 of +$49 cleared; A0's +$48 bit 7 set and +$49 bit 7 cleared;
 * state $30; sound $022E, D1 = 0). Either was clear: it stands (bit 7
 * of +$49 set and its bits 4 and 5 cleared, +$CE and +$D0 cleared, the
 * animation 0, state 2). The dispatcher reads no register it leaves.
 */
void sor2_kind26_hold_end_state(uint32_t self) {
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
    sor2_w16(self + OBJ_WAIT, wait);
    if (wait != 0u) return;
    sor2_w16(self + OBJ_10, 0xFFFFu);
    set_anim(self, 0x44u);
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    const bool holding = (sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u;
    clear8(self + OBJ_FLAGS_49, 0x20u);
    bool both = false;
    if (holding) {
        both = (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) != 0u;
        clear8(held + OBJ_FLAGS_49, 0x10u);
    }
    if (both) {
        set8(self + OBJ_FLAGS_DE, 0x01u);
        clear8(self + OBJ_FLAGS_49, 0x80u);
        set8(held + OBJ_FLAGS_48, 0x80u);
        clear8(held + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x30u);
        sor2_sound_request(SOUND_THROW);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}
