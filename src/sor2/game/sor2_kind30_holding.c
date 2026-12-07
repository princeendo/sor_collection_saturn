/*
 * SoR2 native game logic: enemy kind $1E (table $01907E; M2.2c, Stage 6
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
    OBJ_HOLDING = 0x86u,   /* long: the object it holds */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    STATE_LET_GO = 0x1Eu,
    ANIM_LET_GO = 0x34u,
};

/*
 * @routine $019866
 *
 * Kind $1E holding a player: the hit reaction first ($00541A; taken,
 * nothing more); while +$4A counts down, nothing more. When the held one
 * (+$86, never 0 here) is no longer held (bit 4 of its +$49 clear) it
 * lets go ($01983E). Until the animation ends it attacks ($004FB2, the
 * dispatcher's D3.B `d3`); then +$D0 counts down, and at 0 the held
 * one's bit 4 is cleared, it lets go ($01983E), state $1E, animation
 * $34. The dispatcher reads no register it leaves.
 */
void sor2_kind30_holding_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT_4A);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT_4A, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(sor2_r32(self + OBJ_HOLDING) + OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_kind20_let_go(self);
        return;
    }
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
    sor2_w16(self + OBJ_COUNT_D0, count);
    if (count != 0u) return;
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    sor2_w8(held + OBJ_FLAGS_49, (uint8_t)(sor2_r8(held + OBJ_FLAGS_49) & ~0x10u));
    sor2_kind20_let_go(self);
    sor2_w16(self + OBJ_STATE, STATE_LET_GO);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | ANIM_LET_GO));
}
