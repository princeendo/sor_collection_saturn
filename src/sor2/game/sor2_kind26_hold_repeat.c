/*
 * SoR2 native game logic: enemy kind $26 (table $012948; M2.2c-coverage)
 * striking the player it holds again and again (state $28). No recorded
 * route runs it.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 5: holding */
    OBJ_C3 = 0xC3u,         /* byte: strikes left */
    OBJ_CE = 0xCEu,         /* word: the step */
    OBJ_LEVEL = 0xDFu,      /* byte */
    LEVEL_MAX = 7u,
    STEPS = 0x0133D6u,      /* word offsets by +$CE, from their own address */
};

/*
 * @routine $01339C
 *
 * State $28 of kind $26, set by its hold ($013306, sor2_kind38_hold) at
 * the hold animation's end. When it no longer holds (+$49 bit 5 clear) it
 * gets free and picks a move ($013378: $013382, sor2_kind38_free, then
 * $00F1E8, sor2_enemy_move5). Otherwise the hit reaction ($00541A; taken,
 * nothing more). At the animation's end +$C3 counts down: from 1 or 0 it
 * gets free and picks a move as above, else the animation | $38 again.
 * Before it, by the step +$CE: 0 sets +$C3 = (min(+$DF, 7) + 5) / 2 and
 * step 1; 1 runs the attack's hit test ($004FB2, `d3`: the dispatcher's
 * D3.B). The dispatcher reads no register it leaves.
 */
void sor2_kind26_hold_repeat_state(uint32_t self, uint8_t d3) {
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_kind38_free(self);
        sor2_enemy_move5(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u) {
        const uint8_t left = sor2_r8(self + OBJ_C3);
        sor2_w8(self + OBJ_C3, (uint8_t)(left - 1u));
        if (left <= 1u) {
            sor2_kind38_free(self);
            sor2_enemy_move5(self);
            return;
        }
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x38u));
        return;
    }
    const uint16_t step = sor2_r16(self + OBJ_CE);
    switch (step) {
    case 0u: {
        uint8_t level = sor2_r8(self + OBJ_LEVEL);
        if (level > LEVEL_MAX) level = LEVEL_MAX;
        sor2_w8(self + OBJ_C3, (uint8_t)((level + 5u) >> 1));
        sor2_w16(self + OBJ_CE, 1u);
        return;
    }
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
