/*
 * Signal (enemy kind $12; Y. Signal and R. Signal on Stage 1), M2.2b:
 * handlers of the kind's state table at $016350, which the enemy pass
 * ($00DD8A) indexes by the state word +$00 (state 2 is the first long).
 * Signal is no boss; the file takes this worker's `sor2_boss_` prefix.
 * All are data-pointer entries: the pass calls them through the table
 * (JSR (A0)) with the object in A2, and reads no register or flag they
 * leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word: the state, an index into the state table */
    OBJ_ANIM = 0x0Eu,      /* word: the animation; bit 0: faces left */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_SLIDE = 0x2Au,     /* long: the slide's speed step */
    OBJ_RISE = 0x2Eu,      /* long: the height speed; in the slide, its change */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_FLAGS_48 = 0x48u,  /* byte: bit 7 thrown */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 can be hit, 4 held, 5 holding */
    OBJ_WAIT = 0x4Au,      /* byte: ticks to wait */
    OBJ_GUARD = 0x50u,     /* word: ticks it cannot be grabbed */
    OBJ_SPARK_X = 0x5Au,   /* long: X speed in the air */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height above the shadow (negative up) */
    OBJ_HELD = 0x86u,      /* long: the object held */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's count down */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to go */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    SOUND_THROW = 0x020Cu,
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

static void set_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | m)); }
static void clear_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & (uint8_t)~m)); }

/* Clear bit `m` of the byte at `addr`; was it set (the original's BCLR)? */
static bool take_bit8(uint32_t addr, uint8_t m) {
    const bool was = (sor2_r8(addr) & m) != 0u;
    clear_bit8(addr, m);
    return was;
}

/*
 * @routine $0169B0
 *
 * Signal's state $22 (in the air), `self` (A2): the height +$5E moves by
 * +$2E, which grows by $4000. Once the rise is not negative and the
 * height not negative it lands: bit 7 of +$49 set, Y speed, height and
 * air X speed +$5A 0, animation 0, state 2.
 */
void sor2_signal_air(uint32_t self) {
    const uint32_t rise = sor2_r32(self + OBJ_RISE);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + rise);
    const uint32_t next = rise + 0x4000u;
    sor2_w32(self + OBJ_RISE, next);
    if ((next & 0x80000000u) != 0u) return;
    if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) return;
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w32(self + OBJ_SPARK_X, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/* $016A6E: stand free (the shared ending of $0169F2 and $016A4C): bit 7
 * of +$49 set, bits 4 and 5 cleared, +$CE and +$D0 0, animation 0, state
 * 2. */
static void stand_free(uint32_t self) {
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    clear_bit8(self + OBJ_FLAGS_49, 0x10u);
    clear_bit8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $0169F2
 *
 * Signal's states $1A and $1C (holding a player, +$86), `self` (A2):
 * animation $30 while the count +$D0 runs down. At 0, still holding (bit
 * 5 of +$49) a player still held (bit 4 of its +$49; both bits cleared):
 * the throw (+$DE bit 0 set, bit 7 of +$49 cleared, the player thrown:
 * bit 7 of its +$48 set, of its +$49 cleared; state $20 and the throw's
 * sound). Otherwise it stands free ($016A6E).
 */
void sor2_signal_hold(uint32_t self) {
    set_anim(self, 0x30u);
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if (n != 0u) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if (!take_bit8(self + OBJ_FLAGS_49, 0x20u) || !take_bit8(held + OBJ_FLAGS_49, 0x10u)) {
        stand_free(self);
        return;
    }
    set_bit8(self + OBJ_FLAGS_DE, 1u);
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    set_bit8(held + OBJ_FLAGS_48, 0x80u);
    clear_bit8(held + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x20u);
    sor2_sound_request(SOUND_THROW);
}

/*
 * @routine $016A4C
 *
 * Signal's state $20 (the throw, from $0169F2), `self` (A2): bit 7 of
 * +$49 cleared; at the animation's end (bit 0 of +$1E) it cannot be
 * grabbed for $1E ticks (+$50), bit 0 of +$DE is cleared, it turns
 * around (bit 0 of +$0E flips) and stands free ($016A6E).
 */
void sor2_signal_throw(uint32_t self) {
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    sor2_w16(self + OBJ_GUARD, 0x1Eu);
    clear_bit8(self + OBJ_FLAGS_DE, 1u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    stand_free(self);
}

/*
 * @routine $016A9C
 *
 * Signal's state $1E (the sliding kick), `self` (A2): a hold or hit
 * reaction ($00552C, then $00541A) when one is taken; else, while the
 * wait +$4A runs, it counts down. On frame 2 it slides: X speed +$40 +=
 * +$2A, and +$2A += +$2E; and the kick hits ($004FB2 with `d3`, the
 * dispatcher's D3.B, which it passes down). At the animation's end (bit
 * 0 of +$1E) it stops (X speed 0) and walks: move kind 9, speed $10, the
 * way (bit 1 of $00F234's D1, $0F with no player) * 2, +$D0 a random
 * number below $14 ($00F6A0) + $19, animation 0, state 2.
 */
void sor2_signal_slide(uint32_t self, uint8_t d3) {
    if (sor2_hold_reaction(self)) return;
    if (sor2_hit_reaction(self)) return;
    const uint8_t wait = sor2_r8(self + OBJ_WAIT);
    if (wait != 0u) {
        sor2_w8(self + OBJ_WAIT, (uint8_t)(wait - 1u));
        return;
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        sor2_w32(self + OBJ_SPEED_X, 0u);
        sor2_w16(self + OBJ_MOVE, 9u);
        sor2_w16(self + OBJ_MOVE_D6, 0x10u);
        const sor2_target_t t = sor2_pick_target(self);
        const uint16_t dirs = t.found ? t.dirs : 0x0Fu;
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((dirs & 2u) * 2u));
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x19u));
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME) != 2u) return;
    const uint32_t step = sor2_r32(self + OBJ_SLIDE);
    sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + step);
    sor2_w32(self + OBJ_SLIDE, sor2_r32(self + OBJ_RISE) + step);
    sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $016958
 *
 * Signal's state $16 (waiting to drop in), `self` (A2): on screen past
 * X $40 (camera X $FFFC22 + shadow X) with no player within $40 across
 * ($00F234; or no player) it stays hidden (bit 4 of +$1E cleared).
 * Otherwise it drops in: shown (bit 4 of +$1E set), bit 0 of +$DE
 * cleared, height -$38, rise -$4_0000, animation 6, state $22.
 */
void sor2_signal_wait(uint32_t self) {
    if ((int16_t)(sor2_r16(0xFFFFFC22u) + sor2_r16(self + 0x20u)) >= 0x40) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > 0x40u) {
            clear_bit8(self + OBJ_FRAME_END, 0x10u);
            return;
        }
    }
    set_bit8(self + OBJ_FRAME_END, 0x10u);
    clear_bit8(self + OBJ_FLAGS_DE, 1u);
    sor2_w32(self + OBJ_HEIGHT, 0xFFC80000u);
    sor2_w32(self + OBJ_RISE, 0xFFFC0000u);
    set_anim(self, 6u);
    sor2_w16(self + OBJ_STATE, 0x22u);
}
