/*
 * Enemy kind $26 (M2.2c): its state $0E handler, held from behind, which
 * the enemy dispatcher ($00DD9E) reaches through the kind's state table
 * at $012948 (a long a state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_KIND = 0x0Cu,     /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_48 = 0x48u, /* bit 7: thrown */
    OBJ_FLAGS_49 = 0x49u, /* bit 4 held, 5 holding */
    OBJ_FREEZE = 0x4Au,   /* byte */
    OBJ_50 = 0x50u,       /* word */
    OBJ_HELD_BY = 0x8Au,  /* long: the holder */
    OBJ_CC = 0xCCu,       /* byte: a countdown */
    OBJ_CE = 0xCEu,       /* word */
    OBJ_D0 = 0xD0u,       /* word */
    THROWN_ANIMS = 0x013854u, /* words by the holder's kind */
    HOLDER_GRAB_STATE = 0x1Cu,
    BREAK_SOUND = 0x022Eu,
};

static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $013826
 *
 * State $0E of kind $26 (table $012948): `self` (A2) held from behind by
 * +$8A. Thrown (+$48 bit 7): state $12, +$4A = 0, the linked object
 * knocked off ($011BA2), and the animation the word at $013854 + the
 * holder's kind +$0C. Otherwise free ($00EC22, the tail it jumps to) when
 * the holder's +$49 bit 5 is clear; else the hit reaction ($00541A;
 * taken: nothing more), and while the holder is in state $1C the byte
 * +$CC counts down: below 0 it breaks free (its +$49 bit 4 and the
 * holder's bit 5 cleared, +$50 = $28, +$CE and +$D0 0, state $22,
 * animation | $40, sound $022E). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind26_held_behind(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x12u);
        sor2_w8(self + OBJ_FREEZE, 0u);
        sor2_knock_off_linked(self);
        const uint16_t k = sor2_r16(sor2_r32(self + OBJ_HELD_BY) + OBJ_KIND);
        const uint32_t at = THROWN_ANIMS + (uint32_t)(int32_t)(int16_t)k;
        set_anim(self, sor2_be16(sor2_data(at, 2u)));
        return;
    }
    const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
    if ((sor2_r8(holder + OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_enemy_hold_free(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(holder + OBJ_STATE) != HOLDER_GRAB_STATE) return;
    const uint8_t count = (uint8_t)(sor2_r8(self + OBJ_CC) - 1u);
    sor2_w8(self + OBJ_CC, count);
    if ((count & 0x80u) == 0u) return;
    const uint32_t by = sor2_r32(self + OBJ_HELD_BY);
    clear8(self + OBJ_FLAGS_49, 0x10u);
    clear8(by + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_50, 0x28u);
    sor2_w16(self + OBJ_CE, 0u);
    sor2_w16(self + OBJ_D0, 0u);
    sor2_w16(self + OBJ_STATE, 0x22u);
    set_anim(self, 0x40u);
    sor2_sound_request(BREAK_SOUND);
}
