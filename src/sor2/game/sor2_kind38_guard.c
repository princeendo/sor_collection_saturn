/*
 * SoR2 native game logic: enemy kind $26 (table $012948), how it takes
 * repeated hits, and getting free (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_END = 0x1Eu,  /* byte: bit 0, the animation ended */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7 */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 1 (in the hitter); bit 4 held */
    OBJ_TIMER = 0x50u,     /* word: counts down (the enemy pass) */
    OBJ_HELD_BY = 0x8Au,   /* long: the object holding it, or the hitter */
    OBJ_C3 = 0xC3u,        /* byte */
    OBJ_C4 = 0xC4u,        /* word */
    OBJ_HITS = 0xC6u,      /* byte: hits it takes before it turns */
    OBJ_HITTER_49 = 0xC7u, /* byte: the hitter's +$49 bit 1, last seen */
    OBJ_HITTER_KIND = 0xC8u, /* word: the hitter's kind, last seen */
    OBJ_MOVE = 0xCEu,      /* word */
    OBJ_WAIT = 0xD0u,      /* word */
    ANIM_HOLD_FROM = 0x12u,
    STATE_FREE = 0x02u,
    STATE_DOWN = 0x0Cu,
    ANIM_DOWN = 0x0Cu,
    STATE_TURN = 0x22u,
    ANIM_TURN = 0x40u,
    TURN_TIMER = 0x28u,
    SOUND_TURN = 0x022Eu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $013180
 *
 * State 4 of kind $26 (table $012948): hit. After the hit reaction
 * ($00541A; taken, nothing more), a new hit counts when the hitter (+$8A)
 * has another kind than +$C8 (which then takes it, and +$C7 is cleared)
 * or its +$49 bit 1 changed from +$C7 to clear (+$C7 takes any change): +$C3 is
 * cleared and +$C6 counts down; from 1 or 0 it turns on the hitter
 * (timer +$50 = $28, animation $40, state $22, sound $022E) and nothing
 * more. Then from animation $12 up (unsigned) the held reaction
 * ($00552C; taken, nothing more); with bit 7 of +$48 it goes down
 * (animation $0C, state $0C); else at the animation's end (bit 0 of
 * +$1E) held (bit 4 of +$49) it goes down, else +$D0 cleared, animation
 * 0, state 2. The dispatcher reads no register it leaves.
 */
void sor2_kind38_hit(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    const uint32_t hitter = sor2_r32(self + OBJ_HELD_BY);
    const uint16_t kind = sor2_r16(hitter + OBJ_KIND);
    bool count = false;
    if (kind != sor2_r16(self + OBJ_HITTER_KIND)) {
        sor2_w16(self + OBJ_HITTER_KIND, kind);
        sor2_w8(self + OBJ_HITTER_49, 0u);
        count = true;
    } else {
        const uint8_t bit = (uint8_t)(sor2_r8(hitter + OBJ_FLAGS_49) & 0x02u);
        if (bit != sor2_r8(self + OBJ_HITTER_49)) {
            sor2_w8(self + OBJ_HITTER_49, bit);
            count = bit == 0u;
        }
    }
    if (count) {
        sor2_w8(self + OBJ_C3, 0u);
        const uint8_t hits = sor2_r8(self + OBJ_HITS);
        sor2_w8(self + OBJ_HITS, (uint8_t)(hits - 1u));
        if (hits <= 1u) {
            sor2_w16(self + OBJ_TIMER, TURN_TIMER);
            set_anim(self, ANIM_TURN);
            sor2_w16(self + OBJ_STATE, STATE_TURN);
            sor2_sound_request(SOUND_TURN);
            return;
        }
    }
    if (sor2_r16(self + OBJ_ANIM) >= ANIM_HOLD_FROM && sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) == 0u) return;
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
            sor2_w16(self + OBJ_WAIT, 0u);
            set_anim(self, 0u);
            sor2_w16(self + OBJ_STATE, STATE_FREE);
            return;
        }
    }
    set_anim(self, ANIM_DOWN);
    sor2_w16(self + OBJ_STATE, STATE_DOWN);
}

/*
 * @routine $013382
 *
 * Kind $26 gets free of a hold ($00EC22), then +$D0, +$CE, +$C3 and +$C4
 * are cleared. Its callers ($0132DA, $013378, and $013306's branch here)
 * read no register it leaves.
 */
void sor2_kind38_free(uint32_t self) {
    sor2_enemy_hold_free(self);
    sor2_w16(self + OBJ_WAIT, 0u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w8(self + OBJ_C3, 0u);
    sor2_w16(self + OBJ_C4, 0u);
}
