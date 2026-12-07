/*
 * SoR2 native game logic: enemy kind $22 (table $01751C), waiting to be
 * hit or released, and its sliding attack (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_STEP = 0x16u, /* word: the animation's step */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_ACCEL = 0x2Eu,     /* long: added to +$2A each frame */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7, bit 0 */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 4 held */
    OBJ_PAUSE = 0x4Au,     /* byte: frames of hit pause */
    OBJ_HEIGHT = 0x5Eu,    /* long */
    OBJ_ARMED = 0xC0u,     /* byte: nonzero once the reactions are on */
    OBJ_WAIT = 0xD0u,      /* word: frames left */
    ANIM_HOLD_FROM = 0x12u, /* the held reaction runs from this animation */
    STATE_FREE = 0x02u,
    STATE_DOWN = 0x0Cu,
    ANIM_DOWN = 0x0Cu,
    STATE_RISE = 0x24u,
    ANIM_RISE = 0x1Cu,
    RISE_SPEED = 0x00030000u,
    STATE_SLIDE_END = 0x22u,
    ANIM_SLIDE_END = 0x1Au,
    SOUND_SLIDE = 0x0420u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $017E7C
 *
 * State 4 of kind $22 (table $01751C). The first frame (+$C0 clear) with
 * bit 4 of +$49 clear it rises at once: bit 0 of +$48 set, +$2A =
 * $00030000, animation $1C (keeping the facing bit), state $24.
 * Otherwise +$C0 is set and after the hit reaction ($00541A) and, from
 * animation $12 up (unsigned), the held one ($00552C) (either taken
 * ends the frame): with bit 7 of +$48 set it goes down (animation $0C,
 * state $0C); else at the animation's end (bit 0 of +$1E) +$C0 is
 * cleared and, held (bit 4 of +$49), it goes down, else animation 0 and
 * state 2. The dispatcher reads no register it leaves.
 */
void sor2_kind34_state04(uint32_t self) {
    if (sor2_r8(self + OBJ_ARMED) == 0u && (sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x01u));
        sor2_w32(self + OBJ_SPEED_2A, RISE_SPEED);
        set_anim(self, ANIM_RISE);
        sor2_w16(self + OBJ_STATE, STATE_RISE);
        return;
    }
    sor2_w8(self + OBJ_ARMED, 0xFFu);
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_ANIM) >= ANIM_HOLD_FROM && sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) return;
        sor2_w8(self + OBJ_ARMED, 0u);
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
            set_anim(self, 0u);
            sor2_w16(self + OBJ_STATE, STATE_FREE);
            return;
        }
    }
    set_anim(self, ANIM_DOWN);
    sor2_w16(self + OBJ_STATE, STATE_DOWN);
}

/*
 * @routine $0181D4
 *
 * State $2C of kind $22 (table $01751C): a sliding attack. After the hit
 * reaction ($00541A; taken, nothing more), a hit pause +$4A counts down
 * first. Then X speed +$40 takes +$2A, which gains +$2E; +$D0 counts
 * down, and at 0 the slide ends (+$40 and the height +$5E cleared,
 * animation $1A, state $22). Until then its attack hits the players
 * ($004FB2, with the dispatcher's D3.B `d3`), and on animation step 1
 * frame 8 it requests sound $0420. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind34_slide_attack(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    const uint8_t pause = sor2_r8(self + OBJ_PAUSE);
    if (pause != 0u) {
        sor2_w8(self + OBJ_PAUSE, (uint8_t)(pause - 1u));
        return;
    }
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_2A));
    sor2_w32(self + OBJ_SPEED_2A, sor2_r32(self + OBJ_SPEED_2A) + sor2_r32(self + OBJ_ACCEL));
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_WAIT) - 1u);
    sor2_w16(self + OBJ_WAIT, wait);
    if (wait == 0u) {
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        set_anim(self, ANIM_SLIDE_END);
        sor2_w16(self + OBJ_STATE, STATE_SLIDE_END);
        return;
    }
    sor2_enemy_hit_test(self, d3);
    if (sor2_r16(self + OBJ_ANIM_STEP) == 1u && sor2_r16(self + OBJ_FRAME) == 8u) sor2_sound_request(SOUND_SLIDE);
}
