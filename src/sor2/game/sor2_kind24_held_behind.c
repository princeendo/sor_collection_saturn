/*
 * SoR2 native game logic: enemy kind $24 (table $011DB0; M2.2c-coverage)
 * held from behind by a player (state $0E) and breaking free of it
 * (state $2C). The shared hold reaction ($00552C, sor2_hold_reaction)
 * sets state $0E when a player grabs it from behind; no recorded route
 * did.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* bit 0: the animation's last frame was shown */
    OBJ_FLAGS_48 = 0x48u,  /* bit 7: thrown */
    OBJ_TIMER_50 = 0x50u,  /* word (the holder's) */
    OBJ_HEIGHT = 0x5Eu,    /* long (the holder's) */
    OBJ_HELD_BY = 0x8Au,   /* long: the player holding it */
    OBJ_C3 = 0xC3u,        /* byte: frames held on the ground */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_COUNT = 0xD0u,     /* word */
    HELD_FRAMES = 0x12u,
    STATE_BREAK_FREE = 0x2Cu,
    ANIM_BREAK_FREE = 0x3Cu,
    STATE_HELD_BEHIND = 0x0Eu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/*
 * @routine $012560
 *
 * State $0E of kind $24: held from behind ($00EC54, sor2_enemy_held_behind),
 * then, with the holder (+$8A) on the ground (its height +$5E 0), +$C3
 * counts the frames: at $12 (unsigned) with the holder's +$50 not 0 it
 * stays at $11; with +$50 0 it breaks free (+$CE and +$D0 cleared, state
 * $2C, animation $3C). +$C3 is cleared when it breaks free or the holder
 * is in the air. The dispatcher reads no register it leaves.
 */
void sor2_kind24_held_behind_state(uint32_t self) {
    sor2_enemy_held_behind(self);
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if (sor2_r32(holder + OBJ_HEIGHT) != 0u) {
        sor2_w8(self + OBJ_C3, 0u);
        return;
    }
    const uint8_t held = (uint8_t)(sor2_r8(self + OBJ_C3) + 1u);
    sor2_w8(self + OBJ_C3, held);
    if (held < HELD_FRAMES) return;
    if (sor2_r16(holder + OBJ_TIMER_50) != 0u) {
        sor2_w8(self + OBJ_C3, (uint8_t)(held - 1u));
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
    sor2_w16(self + OBJ_STATE, STATE_BREAK_FREE);
    set_anim(self, ANIM_BREAK_FREE);
    sor2_w8(self + OBJ_C3, 0u);
}

/*
 * @routine $012462
 *
 * State $2C of kind $24: breaking free with a strike. Thrown (+$48 bit 7)
 * it is held from behind again (state $0E, then $00EC54 this frame).
 * Otherwise the hit reaction ($00541A; taken: nothing more); until the
 * animation's last frame the wait ($0127B4; waiting: nothing more) and
 * the attack's hit test ($004FB2, `d3`: the dispatcher's D3.B); at its
 * end animation 0 and state 2. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind24_break_free_state(uint32_t self, uint8_t d3) {
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, STATE_HELD_BEHIND);
        sor2_enemy_held_behind(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) {
        if (sor2_kind24_wait(self)) return;
        sor2_enemy_hit_test(self, d3);
        return;
    }
    set_anim(self, 0x00u);
    sor2_w16(self + OBJ_STATE, 2u);
}
