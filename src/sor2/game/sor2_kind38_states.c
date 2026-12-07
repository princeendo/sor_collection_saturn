/*
 * Enemy kind $26 (the state table at $012948), M2.2c: its states $22
 * ($0129B0) and $0C ($0137A4). The enemy pass ($00DD8A) calls them
 * through the table (JSR (A0)) with the object in A2 and reads no
 * register or flag they leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7 */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 4 held, 5 holding */
    OBJ_COUNT_4A = 0x4Au,  /* byte */
    OBJ_COUNT_50 = 0x50u,  /* word */
    OBJ_HOLDER = 0x8Au,    /* long: the object holding it */
    OBJ_STRUGGLE = 0xCCu,  /* byte: counts down while held */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_MOVE_D0 = 0xD0u,   /* word */
    HELD_ANIMS = 0x0137FAu, /* by the holder's kind: a word, the animation held */
    SOUND_BREAK_FREE = 0x022Eu,
};

/*
 * @routine $0129B0
 *
 * Kind $26, state $22: its hit reaction first ($00541A; taken: nothing
 * more). While the animation runs (+$1E bit 0 clear), its attack against
 * the players ($004FB2, with the dispatcher's D3.B `d3`); at its end the
 * animation 0 with its facing and state 2.
 */
void sor2_kind38_swing_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) {
        sor2_enemy_hit_test(self, d3);
        return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * The code at $013880 (in $0137A4, which $013826's code also reaches):
 * it breaks free of its holder +$8A: its +$49 bit 4 and the holder's bit
 * 5 cleared, +$50 = $28, +$CE = +$D0 = 0, state $22, the animation $40
 * with its facing, sound $022E.
 */
static void break_free(uint32_t self) {
    const uint32_t holder = sor2_r32(self + OBJ_HOLDER);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) & ~0x10u));
    sor2_w8(holder + OBJ_FLAGS_49, (uint8_t)(sor2_r8(holder + OBJ_FLAGS_49) & ~0x20u));
    sor2_w16(self + OBJ_COUNT_50, 0x28u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, 0x22u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | 0x40u));
    sor2_sound_request(SOUND_BREAK_FREE);
}

/*
 * @routine $0137A4
 *
 * Kind $26, state $0C: held. With +$48 bit 7 set: state
 * $10, +$4A = 0, the linked object knocked off ($011BA2), and the
 * animation (with its facing) by the holder +$8A: $2A when the holder's
 * kind is 4 and its animation is $4E or more, $2C when its kind is 0 and
 * its animation $50 or more (unsigned), else the word at $0137FA + kind.
 * With it clear: when the holder no longer holds (its +$49 bit 5 clear) it is
 * let go ($00EC22). Else its hit reaction ($00541A; taken: nothing more),
 * and while the holder is in state $1A, +$CC counts down; below 0 it
 * breaks free ($013880).
 */
void sor2_kind38_held(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x10u);
        sor2_w8(self + OBJ_COUNT_4A, 0u);
        sor2_knock_off_linked(self);
        const uint32_t holder = sor2_r32(self + OBJ_HOLDER);
        const uint16_t kind = sor2_r16(holder + OBJ_KIND);
        uint16_t anim;
        if (kind == 4u && sor2_r16(holder + OBJ_ANIM) >= 0x4Eu) {
            anim = 0x2Au;
        } else if (kind == 0u && sor2_r16(holder + OBJ_ANIM) >= 0x50u) {
            anim = 0x2Cu;
        } else {
            anim = sor2_be16(sor2_data((uint32_t)((int32_t)HELD_ANIMS + (int16_t)kind), 2u));
        }
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
        return;
    }
    const uint32_t holder = sor2_r32(self + OBJ_HOLDER);
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_enemy_hold_free(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) != 0x1Au) return;
    const uint8_t n = (uint8_t)(sor2_r8(self + OBJ_STRUGGLE) - 1u);
    sor2_w8(self + OBJ_STRUGGLE, n);
    if ((n & 0x80u) != 0u) break_free(self);
}
