/*
 * Enemy kinds 8 and $0A (table $013A5A): the state that steps down $10
 * pixels on one frame of its animation (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_SCREEN_Y = 0x06u, /* word: the screen copy of Y */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,  /* word: the animation's step */
    OBJ_FRAME = 0x18u,    /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation's end */
    OBJ_Y = 0x24u,        /* word */
    OBJ_FLAGS_49 = 0x49u, /* bit 7 */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0; bit 4: no area move this frame */
    STEP_Y = 0x10u,
};

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }

/*
 * @routine $014336
 *
 * The hit and hold reactions first ($00541A, $00552C), which end the
 * frame when they start one. At the animation's end (bit 0 of +$1E): the
 * animation 0 (facing kept), state 2, bit 0 of +$DE cleared and bit 7 of
 * +$49 set. Otherwise, when +$16 is 1 and the frame +$18 is 2, Y +$24 and
 * its screen copy +$06 go down $10 (word adds); then bit 4 of +$DE is set
 * (no area move this frame). The dispatcher reads no register it leaves.
 */
void sor2_kind8_step_down_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        sor2_w16(self + OBJ_STATE, 2u);
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
        set8(self + OBJ_FLAGS_49, 0x80u);
        return;
    }
    if (sor2_r16(self + OBJ_ANIM_16) == 1u && sor2_r16(self + OBJ_FRAME) == 2u) {
        sor2_w16(self + OBJ_Y, (uint16_t)(sor2_r16(self + OBJ_Y) + STEP_Y));
        sor2_w16(self + OBJ_SCREEN_Y, (uint16_t)(sor2_r16(self + OBJ_SCREEN_Y) + STEP_Y));
    }
    set8(self + OBJ_FLAGS_DE, 0x10u);
}
