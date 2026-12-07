/*
 * SoR2 native game logic: enemy kind $24 (table $011DB0; M2.2c, Stage 5
 * on) holding a player.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 4, held */
    OBJ_WAIT_4A = 0x4Au,   /* byte */
    OBJ_HOLDING = 0x86u,   /* long: the object it holds, or 0 */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    STATE_LET_GO = 0x1Eu,
    ANIM_LET_GO = 0x38u,
    SOUND_HOLD = 0x022Fu,
};

/*
 * @routine $0123EE
 *
 * Kind $24 holding a player: the hit reaction first ($00541A; taken,
 * nothing more); while +$4A counts down, nothing more. With nothing held
 * (+$86 0, or the held one's bit 4 of +$49 clear) it stands ($0123BE).
 * Until the animation ends it attacks ($004FB2, the dispatcher's D3.B
 * `d3`); then each frame +$D0 counts down with sound $022F, and at 0 it
 * lets go: the held one's bit 4 of +$49 cleared, it stands ($0123BE),
 * then state $1E, animation $38. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind36_holding_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT_4A, (uint8_t)(wait - 1u));
        return;
    }
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    if (held == 0u || (sor2_r8(held + OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_kind36_stand(self);
        return;
    }
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
    sor2_w16(self + OBJ_COUNT_D0, count);
    if (count != 0u) {
        sor2_sound_request(SOUND_HOLD);
        return;
    }
    const uint32_t still = sor2_r32(self + OBJ_HOLDING);
    if (still != 0u) sor2_w8(still + OBJ_FLAGS_49, (uint8_t)(sor2_r8(still + OBJ_FLAGS_49) & ~0x10u));
    sor2_kind36_stand(self);
    sor2_w16(self + OBJ_STATE, STATE_LET_GO);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_LET_GO));
}
