/*
 * Kind $26 enemies (state table $012948): state $2E, an attack played
 * to its end (M2.2c, Stage 4).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu, /* byte; bit 0: the animation's last frame shown */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_COUNT_D0 = 0xD0u, /* word */
};

/*
 * @routine $0135BA
 *
 * Kind $26 state $2E, with the dispatcher's D3.B `d3` for the attack
 * test: the hit and hold reactions ($00541A, $00552C) and the wait
 * ($0127B4) first (taken: nothing more). Until the animation's last
 * frame is shown (+$1E bit 0) it attacks ($004FB2); then +$D0 and +$CE
 * are cleared, animation 0 and state 2. The dispatcher reads no register
 * it leaves.
 */
void sor2_kind26_attack_end(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_kind24_wait(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    sor2_w16(self + OBJ_COUNT_D0, 0u);
    sor2_w16(self + OBJ_MOVE_CE, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
    sor2_w16(self + OBJ_STATE, 0x0002u);
}
