/*
 * Kind $30 enemies' throwing states (state table $01E674, Stage 8,
 * M2.2c): a throw along the curve +$C0 every eighth frame, and sparks,
 * then the next state.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_SPEED_2A = 0x2Au,  /* long */
    OBJ_SPEED_2E = 0x2Eu,  /* long */
    OBJ_TURN = 0xC0u,      /* word: the throw's index into the speed tables */
    OBJ_TURN_STEP = 0xC2u, /* word: added to +$C0 each throw */
    OBJ_THROWS = 0xCEu,    /* word */
    OBJ_COUNT = 0xD0u,     /* word: frames left in the state */
    SPEED_2A_TABLE = 0x01E64Fu, /* bytes, by +$C0 */
    SPEED_2E_TABLE = 0x01E646u, /* bytes, by +$C0 */
    SOUND_THROW = 0x0444u,
};

static void set_state(uint32_t self, uint16_t state, uint16_t anim) {
    sor2_w16(self + OBJ_STATE, state);
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/*
 * @routine $01F0FE
 *
 * Every eighth frame (+$D0 & 7 = 0) kind $30 `self` (A2) throws: with
 * i = +$C0 (a word), +$C0 += +$C2, plus $24 when that is negative; a free
 * item object ($010F6C; none, nothing) gets the speeds +$2A and +$2E, the
 * bytes at $01E64F + i and $01E646 + i times $4000, is set up ($01F160)
 * with `dx` (D0), `dy` (D1) and `anim` (D5.W), and sound $0444 is
 * requested. Its callers ($01EF90, $01EFE6, $01F058) read no register it
 * leaves.
 */
void sor2_kind48_throw(uint32_t self, uint32_t dx, uint32_t dy, uint16_t anim) {
    if ((sor2_r8(self + OBJ_COUNT + 1u) & 7u) != 0u) return;
    const uint16_t i = sor2_r16(self + OBJ_TURN);
    const uint16_t turn = (uint16_t)(i + sor2_r16(self + OBJ_TURN_STEP));
    sor2_w16(self + OBJ_TURN, turn);
    if ((turn & 0x8000u) != 0u) sor2_w16(self + OBJ_TURN, (uint16_t)(turn + 0x24u));
    const int32_t at = (int16_t)i;
    const uint32_t s2a = (uint32_t)*sor2_data((uint32_t)((int32_t)SPEED_2A_TABLE + at), 1u) << 14;
    const uint32_t s2e = (uint32_t)*sor2_data((uint32_t)((int32_t)SPEED_2E_TABLE + at), 1u) << 14;
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) return;
    sor2_w32(s.obj + OBJ_SPEED_2A, s2a);
    sor2_w32(s.obj + OBJ_SPEED_2E, s2e);
    sor2_kind30_throw_setup(s.obj, self, dx, dy, anim);
    sor2_sound_request(SOUND_THROW);
}

/* The end of a throwing state: +$D0 counts down; at 0, `next` when +$CE
 * is 0 (with `count` frames and animation `anim`), else `other` (with
 * `other_count` frames and animation `other_anim`). */
static void count_down(uint32_t self, uint16_t count, uint16_t state, uint16_t anim, uint16_t other_count,
                       uint16_t other_state, uint16_t other_anim) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if (n != 0u) return;
    if (sor2_r16(self + OBJ_THROWS) == 0u) {
        sor2_w16(self + OBJ_COUNT, count);
        set_state(self, state, anim);
    } else {
        sor2_w16(self + OBJ_COUNT, other_count);
        set_state(self, other_state, other_anim);
    }
}

/*
 * @routine $01EF74
 *
 * Kind $30's state $26: the hit and hold reactions first ($00541A,
 * $00552C; taken: nothing more); a throw ($01F0FE: X - $38, Y - $40,
 * animation $3C) and sparks ($01F1D4: X speed $FFFFC000, Y - 1); then at
 * the end of +$D0, with +$CE 0, +$D0 = $20 and state $26 again
 * (animation $1E); else (the code at $01EF58) +$CE and +$D0 0 and state
 * 2 (animation 0). The enemy pass reads no register it leaves.
 */
void sor2_kind48_throw_high(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    sor2_kind48_throw(self, 0xFFC80000u, 0xFFC00000u, 0x003Cu);
    sor2_kind30_spark_from(self, 0xFFFFC000u, 0xFFFFu);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if (n != 0u) return;
    if (sor2_r16(self + OBJ_THROWS) != 0u) {
        sor2_w16(self + OBJ_THROWS, 0u);
        sor2_w16(self + OBJ_COUNT, 0u);
        set_state(self, 0x0002u, 0x0000u);
        return;
    }
    sor2_w16(self + OBJ_COUNT, 0x0020u);
    set_state(self, 0x0026u, 0x001Eu);
}

/*
 * @routine $01EFCA
 *
 * Kind $30's state $28: the reactions as $01EF74; a throw (X - $28, Y -
 * $28, animation $3E) and sparks (X speed $FFFF0000, Y - 1); at the end
 * of +$D0, with +$CE 0, +$D0 = $20 and state $28 (animation $20), else
 * +$D0 = $18 and state $24 (animation $1C). The enemy pass reads no
 * register it leaves.
 */
void sor2_kind48_throw_mid(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    sor2_kind48_throw(self, 0xFFD80000u, 0xFFD80000u, 0x003Eu);
    sor2_kind30_spark_from(self, 0xFFFF0000u, 0xFFFFu);
    count_down(self, 0x0020u, 0x0028u, 0x0020u, 0x0018u, 0x0024u, 0x001Cu);
}

/*
 * @routine $01F03C
 *
 * Kind $30's state $2A: the reactions as $01EF74; a throw (X - 7, Y -
 * $38, animation $40) and sparks (X speed $FFFE6000, Y + 1); at the end
 * of +$D0, with +$CE 0: +$CE + 1, +$C0 = 9, +$C2 = -1, +$D0 = $18 and
 * state $28 (animation $20); else +$D0 = $20 and state $26 (animation
 * $1E). The enemy pass reads no register it leaves.
 */
void sor2_kind48_throw_low(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    sor2_kind48_throw(self, 0xFFF90000u, 0xFFC80000u, 0x0040u);
    sor2_kind30_spark_from(self, 0xFFFE6000u, 0x0001u);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    if (n != 0u) return;
    if (sor2_r16(self + OBJ_THROWS) == 0u) {
        sor2_w16(self + OBJ_THROWS, (uint16_t)(sor2_r16(self + OBJ_THROWS) + 1u));
        sor2_w16(self + OBJ_TURN, 0x0009u);
        sor2_w16(self + OBJ_TURN_STEP, 0xFFFFu);
        sor2_w16(self + OBJ_COUNT, 0x0018u);
        set_state(self, 0x0028u, 0x0020u);
    } else {
        sor2_w16(self + OBJ_COUNT, 0x0020u);
        set_state(self, 0x0026u, 0x001Eu);
    }
}
