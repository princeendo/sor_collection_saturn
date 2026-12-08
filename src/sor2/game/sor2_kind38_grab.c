/*
 * Enemy kind $26 (38) (M2.2c): the handler for state $24 of its table at
 * $012948 (a grab), which the enemy dispatcher ($00DD9E) reaches from
 * Stage 4 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: the facing */
    OBJ_FLAGS_49 = 0x49u, /* bit 7: can be hit; bit 5: holding */
    OBJ_CE = 0xCEu,       /* word: the step of the grab */
    OBJ_D0 = 0xD0u,       /* word */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0 */
    STATE_STAND = 2u,
};

/*
 * @routine $01323A
 *
 * State $24 of kind $26: `self` (A2) grabbing a player. When it no longer
 * holds (+$49 bit 5 clear; the code at $0132DA) it gets free ($013382,
 * sor2_kind38_free, which already does the same to +$49 bit 7, the
 * animation and the state), then +$49 bit 7 is set, +$DE bit 0 cleared, +$D0
 * and +$CE cleared, the animation 0 (the facing kept) and state 2.
 *
 * Still holding (the code at $013244: the hit reaction $00541A, the
 * countdown +$C3, then the steps of +$CE through the table at $013278)
 * no route runs, and it stops at sor2_outside_slice: its step 0 clears
 * bit 7 of +$49 of the object in A3, which it loads from +$86 only on
 * the frame +$C3 runs out. On other frames A3 is whatever earlier code
 * left (the enemy pass $00DD9E does not set it; $FFFA00 at both of the
 * route's calls), so that path needs a contract for A3 first.
 * Traced (W9-G, 2026-12-08): step 0 runs on the first frame in state
 * $24 (+$CE = 0). The grab that sets bit 5 ($01316C, after $01314A
 * clears +$CE) sets +$C3 = $16 ($013082, sor2_kind38_walk.c), so that
 * frame counts it to $15 and never loads A3; $00541A returns at once
 * (bit 2 clear) or returns past the handler, and $00F234 (step 0's call)
 * sets A0 only. So step 0's BCLR #7,$49(A3) always hits the A3 that the
 * code before this enemy's dispatch left: the previous enemy slot's
 * handler (or $00EDDC after it), or for slot $FFF100 the code before the
 * enemy pass. That is an unknown leftover; no C caller knows it.
 * The dispatcher reads no register it leaves.
 */
void sor2_kind38_grab_state(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u) {
        sor2_outside_slice(0x013244u);
        return;
    }
    sor2_kind38_free(self);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, STATE_STAND);
}
