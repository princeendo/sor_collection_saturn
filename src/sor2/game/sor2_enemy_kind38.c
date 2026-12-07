/*
 * Enemy kind $26 (38) (M2.2c): the handler for state $26 of its table at
 * $012948, which the enemy dispatcher ($00DD9E) reaches from Stage 4 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FRAME = 0x18u,      /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 5: holding */
    OBJ_C3 = 0xC3u,         /* byte */
    OBJ_C4 = 0xC4u,         /* word */
    OBJ_CE = 0xCEu,         /* word: the step of the hold */
    OBJ_D0 = 0xD0u,         /* word */
    STEPS = 0x01332Au,      /* word offsets by +$CE, from their own address */
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

/*
 * @routine $013306
 *
 * State $26 of kind $26: `self` (A2) holding a player. When it no longer
 * holds (+$49 bit 5 clear) it gets free ($013382, sor2_kind38_free:
 * $00EC22, then +$D0, +$CE, +$C3 and +$C4 cleared). Otherwise the hit
 * reaction ($00541A; taken, it ends the frame); at the animation's end
 * +$D0 and +$CE are cleared, animation | $38 and state $28. Before it, by the step +$CE: 0, up to
 * frame +$18 = 3, clears +$C3 and +$C4, takes animation | $36 and step
 * 1; 1 runs the attack's hit test ($004FB2, `d3`: the dispatcher's
 * D3.B). The dispatcher reads no register it leaves.
 */
void sor2_kind38_hold(uint32_t self, uint8_t d3) {
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_kind38_free(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_D0, 0u);
        sor2_w16(self + OBJ_CE, 0u);
        set_anim(self, 0x38u);
        sor2_w16(self + OBJ_STATE, 0x28u);
        return;
    }
    const uint16_t step = sor2_r16(self + OBJ_CE);
    switch (step) {
    case 0u:
        if (sor2_r16(self + OBJ_FRAME) > 3u) return;
        sor2_w8(self + OBJ_C3, 0u);
        sor2_w16(self + OBJ_C4, 0u);
        set_anim(self, 0x36u);
        sor2_w16(self + OBJ_CE, 1u);
        return;
    case 1u:
        sor2_enemy_hit_test(self, d3);
        return;
    default: { /* past the table: whatever its words point at */
        const uint32_t at = STEPS + (uint32_t)(int32_t)(int16_t)(uint16_t)(step * 2u);
        sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
        return;
    }
    }
}
