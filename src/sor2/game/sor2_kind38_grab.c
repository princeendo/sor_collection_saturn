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
    OBJ_FACING = 0x0Fu,   /* byte; bit 0 */
    OBJ_FRAME = 0x18u,    /* word: the animation's frame */
    OBJ_ANIM_END = 0x1Eu, /* byte: bit 0, the animation ended */
    OBJ_FLAGS_48 = 0x48u, /* bit 7 */
    OBJ_FLAGS_49 = 0x49u, /* bit 7: can be hit; bit 5: holding */
    OBJ_HELD = 0x86u,     /* long: the object it holds */
    OBJ_COUNT = 0xC3u,    /* byte: counts down while it holds */
    OBJ_CE = 0xCEu,       /* word: the step of the grab */
    OBJ_D0 = 0xD0u,       /* word */
    OBJ_FLAGS_DE = 0xDEu, /* bit 0 */
    STATE_STAND = 2u,
    /* The A3 step 0 clears +$49 bit 7 of when +$C3 did not run out this
     * frame (D-122): the touch scan $004B18's A3 when it touches no item. */
    SCAN_LEFT_A3 = 0xFFFFFA00u,
};

/* The code at $0132DA: no longer holding (or the held animation ended),
 * it gets free ($013382, sor2_kind38_free, which already does the same to
 * +$49 bit 7, the animation and the state), then +$49 bit 7 is set, +$DE
 * bit 0 cleared, +$D0 and +$CE cleared, the animation 0 (the facing kept)
 * and state 2. */
static void let_go(uint32_t self) {
    sor2_kind38_free(self);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, STATE_STAND);
}

/*
 * @routine $013244
 *
 * State $24 of kind $26 while `self` (A2) still holds (+$49 bit 5 set).
 * The hit reaction first ($00541A; taken, nothing more). When the
 * animation has ended (+$1E bit 0) it lets go (the code at $0132DA).
 * Else the count +$C3, when not 0, counts down; when it runs out, A3 =
 * the held object (+$86) and bit 7 of its +$48 is set. Then the step +$CE
 * (the table at $013278):
 *   0 ($013280): with the target from $00F234 (D1 bit 0: not to the
 *     left; no target: D1 = $0F) +$CE = 1 when it is not to the left,
 *     else 2; +$DE bit 0 set, +$49 bit 7 cleared, and bit 7 of +$49 of
 *     A3 cleared (D-122, below);
 *   1 ($0132AE): at frame 3 (+$18) the facing (+$0F bit 0) cleared and
 *     +$CE = 3;
 *   2 ($0132C4): at frame 3 the facing set and +$CE = 3;
 *   3 ($013304): nothing.
 * No writer sets +$CE above 3 in this state (the grab $01314A clears it;
 * steps 0-2 set 1-3). No route runs this path: only grab_any ($01302E,
 * with $FFFC6A below 4, probably an easier difficulty; 4 on every route)
 * enters state $24 holding (research/m2.2c-a3-contract.md).
 * The dispatcher reads no register it leaves.
 */
void sor2_kind38_grab_holding(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
        let_go(self);
        return;
    }
    uint32_t a3 = SCAN_LEFT_A3;
    const uint8_t count = sor2_r8(self + OBJ_COUNT);
    if (count != 0u) {
        sor2_w8(self + OBJ_COUNT, (uint8_t)(count - 1u));
        if (count == 1u) {
            /* $013260: A3 is the held object, as on the 68000. */
            a3 = sor2_r32(self + OBJ_HELD);
            sor2_w8(a3 + OBJ_FLAGS_48, (uint8_t)(sor2_r8(a3 + OBJ_FLAGS_48) | 0x80u));
        }
    }
    switch (sor2_r16(self + OBJ_CE)) {
    case 0u: {
        const sor2_target_t t = sor2_pick_target(self);
        const uint8_t dirs = t.found ? t.dirs : 0x0Fu;
        sor2_w16(self + OBJ_CE, (dirs & 0x01u) != 0u ? 1u : 2u);
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x01u));
        sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x80u));
        /*
         * D-122, a documented difference (Colin, option C,
         * research/m2.2c-a3-contract.md): the 68000's BCLR #7,$49(A3) at
         * $0132A6 clears that bit on whatever A3 the code before the
         * enemy's dispatch left, unless +$C3 ran out just above. In slot
         * $FFF100 that is the touch scan $004B18's A3: a touched item, or
         * $FFFA00 when it touched none; in other slots, the previous
         * slot's handler's leftover (or $00EDDC's). The C uses $FFFA00
         * there, the A3 of all 14 forced runs (clears bit 7 of $FFFA49).
         * It differs only when a touched item or another slot's leftover
         * is in A3 on a grab's first held frame.
         */
        sor2_w8(a3 + OBJ_FLAGS_49, (uint8_t)(sor2_r8(a3 + OBJ_FLAGS_49) & ~0x80u));
        break;
    }
    case 1u:
        if (sor2_r16(self + OBJ_FRAME) == 3u) {
            sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) & ~0x01u));
            sor2_w16(self + OBJ_CE, 3u);
        }
        break;
    case 2u:
        if (sor2_r16(self + OBJ_FRAME) == 3u) {
            sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) | 0x01u));
            sor2_w16(self + OBJ_CE, 3u);
        }
        break;
    default: /* 3: nothing */
        break;
    }
}

/*
 * @routine $01323A
 *
 * State $24 of kind $26: `self` (A2) grabbing a player. Still holding
 * (+$49 bit 5 set) it goes on at $013244 (sor2_kind38_grab_holding).
 * When it no longer holds it lets go (the code at $0132DA, let_go).
 * The dispatcher reads no register it leaves.
 */
void sor2_kind38_grab_state(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) != 0u) {
        sor2_kind38_grab_holding(self);
        return;
    }
    let_go(self);
}
