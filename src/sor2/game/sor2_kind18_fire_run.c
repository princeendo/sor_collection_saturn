/*
 * Kind $18 running with its flame (table $016B6A, M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au, /* long */
    OBJ_SPEED_2E = 0x2Eu, /* long */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_FLAMES = 0xAAu,   /* long: the effect chain's slot */
    OBJ_MOVE_CE = 0xCEu,  /* word */
    OBJ_COUNT_D0 = 0xD0u, /* word: frames left */
    ATTACK_BELOW = 0x006Cu,
};

/*
 * @routine $017132
 *
 * A state of kind $18 (table $016B6A) for `self` (A2): after the hit and
 * held reactions ($00541A, $00552C; taken: nothing more), +$D0 counts
 * down. Below 0, or when the move clamps X: animation 0 with its facing,
 * state 2, +$CE and +$D0 cleared. Otherwise the flame ($017190, from the
 * chain at +$AA), the speeds +$40 = +$2A and +$44 = +$2E, the move in
 * the area ($00EDDC), and while +$D0 is below $6C (unsigned) the attack
 * on the players ($004FB2) with the D3.B the move leaves. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind18_fire_run_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint16_t left = (uint16_t)(sor2_r16(self + OBJ_COUNT_D0) - 1u);
    sor2_w16(self + OBJ_COUNT_D0, left);
    if ((left & 0x8000u) == 0u) {
        sor2_enemy_shot(self, sor2_r32(self + OBJ_FLAMES));
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
        sor2_w32(self + OBJ_SPEED_Y, sor2_r32(self + OBJ_SPEED_2E));
        const sor2_area_t area = sor2_move_in_area(self);
        if (area.clamped == 0u) {
            if (sor2_r16(self + OBJ_COUNT_D0) < ATTACK_BELOW) sor2_enemy_hit_test(self, area.on_edge);
            return;
        }
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0x0001u));
    sor2_w16(self + OBJ_STATE, 0x0002u);
    sor2_w16(self + OBJ_MOVE_CE, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0u);
}
