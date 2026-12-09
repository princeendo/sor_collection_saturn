/*
 * SoR2 native game logic: enemy kind $14 (table $01C110) lurking off
 * screen until a player comes near (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_TAG = 0x0Au,        /* byte: bit 7 */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_X = 0x20u,          /* word: X in the stage */
    OBJ_SPEED_2A = 0x2Au,   /* long */
    OBJ_SPEED_2E = 0x2Eu,   /* long */
    OBJ_FLAGS_49 = 0x49u,   /* byte */
    OBJ_MOVE = 0xCEu,       /* word */
    OBJ_WAIT = 0xD0u,       /* word */
    OBJ_FLAGS_DE = 0xDEu,   /* byte: bit 0; bit 4: no move by speed this frame */
    CAMERA_X = 0xFFFFFC22u, /* word: added to an object's X for its screen X */
    WAKE_RANGE_X = 0x60u,   /* |dX| up to this wakes it */
    STATE_WOKEN = 0x34u,
    ANIM_WOKEN = 0x04u,
};

static const int16_t WAKE_SCREEN_X = 0x20; /* screen X left of which it wakes */

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/*
 * @routine $01D4C2
 *
 * State $22 of kind $14 (table $01C110; $01C442 also jumps here): after
 * the hit and held reactions ($00541A, $00552C; either taken ends the
 * frame) it stays put (bit 4 of +$DE) until its screen X (camera $FFFC22
 * + X +$20, a signed word) is left of $20, or a target ($00F234) is
 * within $60 across (unsigned). Then state $34, animation 4 (keeping the
 * facing bit), +$CE, +$D0 and the speeds +$2A, +$2E cleared, bit 7 of
 * +$49 set, bit 0 of +$DE and bit 7 of +$0A cleared. It returns the
 * D3.B it leaves: what $00F234 leaves when it ran (sor2_target_d3), else
 * `d3`; with +$DE bit 4 set the enemy pass hands it to the next handler.
 * What the reactions leave is not modelled (`d3`).
 */
uint8_t sor2_kind20_lurk(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return d3;
    if (sor2_hold_reaction(self)) return d3;
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (x >= WAKE_SCREEN_X) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > WAKE_RANGE_X) {
            set8(self + OBJ_FLAGS_DE, 0x10u);
            return d3;
        }
    }
    sor2_w16(self + OBJ_STATE, STATE_WOKEN);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_WOKEN));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_WAIT, 0u);
    sor2_w32(self + OBJ_SPEED_2A, 0u);
    sor2_w32(self + OBJ_SPEED_2E, 0u);
    set8(self + OBJ_FLAGS_49, 0x80u);
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_TAG, 0x80u);
    return d3;
}
