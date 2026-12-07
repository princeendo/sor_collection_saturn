/*
 * Enemy kind $30 (M2.2c, Stage 8): three more of its states in the
 * kind's state table at $01E674 (a long a state, slot state / 2 - 1):
 * moving the debris, joining the fight, and knocked down.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word */
    OBJ_ANIM = 0x0Eu,     /* word; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu, /* bit 0: the animation has ended */
    OBJ_FLAGS_48 = 0x48u, /* byte: bit 7, hit while down */
    OBJ_FLAGS_49 = 0x49u, /* byte: bit 7 in play */
    OBJ_COUNT_50 = 0x50u, /* word */
    OBJ_LIFE = 0x80u,     /* word */
    OBJ_LIVES = 0x82u,    /* word: extra bars of life */
    OBJ_DAMAGE = 0x8Eu,   /* word: the hit's damage */
    OBJ_BAR_90 = 0x90u,   /* word */
    OBJ_MOVE = 0xCEu,     /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,  /* word */
    OBJ_MOVE_D6 = 0xD6u,  /* word */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    OBJ_MOVE_D0_SET = 0xECu, /* byte: +$D0's value */
    OBJ_MOVE_D6_BASE = 0xEDu, /* byte */
    OBJ_MOVE_D6_RANGE = 0xEEu, /* byte */
    DEBRIS_RECORDS = 0xFFFFA900u, /* $20 bytes each */
    DEBRIS_SLOTS = 0xFFFFFA60u,   /* the effect slots that show them */
    DEBRIS_COUNT = 13u,
    DEBRIS_STRIDE = 0x20u,
    ENEMY_TALLY = 0xFFFFFCD2u, /* long */
    LIFE_BAR = 0x68u,
    STATE_DEFEATED_FALL = 0x06u,
    STATE_FIGHT = 0x02u,
    MOVE_KIND = 0x02u,
    JOIN_WAIT = 0x1Eu,
    SOUND_JOIN = 0x0113u,
};

/*
 * @routine $01F0BE
 *
 * Kind $30 state $2A: the thirteen debris records at $FFA900 move, each
 * with its effect slot at $FFFA60: slot state 1 with gravity $5000
 * ($01F2C4), state 2 with $2000 ($01F2BA), any other (or negative) not.
 * It keeps A2 (`self` is not used). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind30_debris_state(void) {
    for (unsigned i = 0; i < DEBRIS_COUNT; i++) {
        const uint32_t rec = DEBRIS_RECORDS + i * DEBRIS_STRIDE;
        const uint32_t slot = DEBRIS_SLOTS + i * DEBRIS_STRIDE;
        const uint16_t state = sor2_r16(slot);
        if ((state & 0x8000u) != 0u) continue;
        if (state == 1u)
            sor2_debris_step_heavy(rec, slot);
        else if (state == 2u)
            sor2_debris_step_light(rec, slot);
    }
}

/*
 * @routine $01EEF6
 *
 * Kind $30 state $22: once its animation has ended (+$1E bit 0), `self`
 * (A2) joins the fight: +$DE bit 0 cleared, +$49 bit 7 set, the long at
 * $FFFCD2 + 2, sound $0113, move kind 2 (+$CE) with +$D6 = +$ED + a
 * random number below +$EE ($00F686; a byte, zero-extended) and +$D0 =
 * +$EC (zero-extended), +$50 = $1E, animation 0 (the facing kept) and
 * state 2. The dispatcher reads no register it leaves.
 */
void sor2_kind30_join_fight_state(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) == 0u) return;
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    sor2_w32(ENEMY_TALLY, sor2_r32(ENEMY_TALLY) + 2u);
    sor2_sound_request(SOUND_JOIN);
    sor2_w16(self + OBJ_MOVE, MOVE_KIND);
    const uint8_t extra = (uint8_t)sor2_random_below8(sor2_r8(self + OBJ_MOVE_D6_RANGE));
    sor2_w16(self + OBJ_MOVE_D6, (uint8_t)(extra + sor2_r8(self + OBJ_MOVE_D6_BASE)));
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + OBJ_MOVE_D0_SET));
    sor2_w16(self + OBJ_COUNT_50, JOIN_WAIT);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, STATE_FIGHT);
}

/*
 * @routine $01F4FC
 *
 * Kind $30 state $0A, knocked down. Hit while down (+$48 bit 7 and a
 * damage +$8E): the damage is cleared and taken off the life +$80. Out
 * of life (the life not above the damage) with a bar left (+$82), the
 * bar is used: +$80 gains $68, +$90 = $0C. Out of life and bars: +$49 =
 * 0, state 6, and it falls defeated ($01F37C, its tail). Otherwise it
 * stays down ($00E964, its tail). The dispatcher reads no register it
 * leaves.
 */
void sor2_kind30_knocked_down_state(uint32_t self) {
    const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) != 0u && damage != 0u) {
        sor2_w16(self + OBJ_DAMAGE, 0u);
        const uint16_t life = sor2_r16(self + OBJ_LIFE);
        sor2_w16(self + OBJ_LIFE, (uint16_t)(life - damage));
        if (life <= damage) {
            if (sor2_r16(self + OBJ_LIVES) == 0u) {
                sor2_w8(self + OBJ_FLAGS_49, 0u);
                sor2_w16(self + OBJ_STATE, STATE_DEFEATED_FALL);
                sor2_kind30_defeated_fall(self);
                return;
            }
            sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u));
            sor2_w16(self + OBJ_LIFE, (uint16_t)(sor2_r16(self + OBJ_LIFE) + LIFE_BAR));
            sor2_w16(self + OBJ_BAR_90, 0x000Cu);
        }
    }
    sor2_enemy_knocked_down(self);
}
