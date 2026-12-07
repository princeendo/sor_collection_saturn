/*
 * Enemy kind $14 (table $01C110): the split into a twin ($01D050) and the
 * states that move a pair across the screen before it splits or leaves
 * (M2.2c, Stage 2 on). Two shared endings, $01CD36 (split and leap) and
 * $01D1F8 (remove the pair), are static helpers here.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_POS_X = 0x02u,     /* long */
    OBJ_POS_Y = 0x06u,     /* long */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 (the byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,    /* byte; bit 0: faces left */
    OBJ_FLAGS_1E = 0x1Eu,  /* byte */
    OBJ_X = 0x20u,         /* long: the shadow position (its word: the screen X) */
    OBJ_Y = 0x24u,         /* long */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_LINKED = 0x32u,    /* byte; bit 0: +$34 holds a linked object */
    OBJ_LINK = 0x34u,      /* long */
    OBJ_MOVE_X = 0x40u,    /* long: the X move this frame */
    OBJ_FLAGS_48 = 0x48u,  /* byte */
    OBJ_HIT = 0x49u,       /* byte */
    OBJ_TIMER_4C = 0x4Cu,  /* word */
    OBJ_SPEED_5A = 0x5Au,  /* long */
    OBJ_SPEED_5E = 0x5Eu,  /* long */
    OBJ_SPIN_78 = 0x78u,   /* long */
    OBJ_FALL_92 = 0x92u,   /* word */
    OBJ_SPEED_AA = 0xAAu,  /* long */
    OBJ_TWIN = 0xC0u,      /* long: the twin object */
    OBJ_ANIM_C8 = 0xC8u,   /* word: the animation kept for the twin */
    OBJ_SPLIT = 0xCAu,     /* byte: nonzero until the pair splits */
    OBJ_LEAVE = 0xCBu,     /* byte: 1 leaves the screen without splitting */
    OBJ_MOVE_CE = 0xCEu,   /* word */
    OBJ_COUNT_D0 = 0xD0u,  /* word */
    OBJ_FLAGS_DE = 0xDEu,  /* byte */
    OBJ_SPEED_FF = 0xFFu,  /* byte: the speed (<< 12, a long) */
    CAMERA_X = 0xFFFFFC22u, /* word: added to +$20 for the screen X */
    STAGE_FLAGS = 0xFFFFFC11u, /* byte; bit 0 */
    SOUND_SPLIT = 0x0214u,
};

static void clr8(uint32_t at, uint8_t bits) { sor2_w8(at, (uint8_t)(sor2_r8(at) & ~bits)); }
static void set8(uint32_t at, uint8_t bits) { sor2_w8(at, (uint8_t)(sor2_r8(at) | bits)); }

/* +$0E keeps its facing (bit 0) and takes `anim`. */
static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x0001u) | anim));
}

static bool faces_left(uint32_t self) { return (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u; }

/* The speed +$FF as a long: the byte << 12 (MOVEQ #0; MOVE.B; SWAP; LSR.L #4). */
static uint32_t own_speed(uint32_t self) { return (uint32_t)sor2_r8(self + OBJ_SPEED_FF) << 12; }

/* +$40 = +$2A, negated when self faces right. */
static void set_move_x(uint32_t self) {
    const uint32_t v = sor2_r32(self + OBJ_SPEED_X);
    sor2_w32(self + OBJ_MOVE_X, faces_left(self) ? v : 0u - v);
}

/* The screen X: $FFFC22 + the word +$20, as a signed word. */
static int16_t screen_x(uint32_t self) {
    return (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
}

/*
 * @routine $01D050
 *
 * Split `self` (A2) into its twin, once: with +$CA nonzero (cleared
 * here), the twin +$C0 becomes a copy ($01CB44) and then gets +$1E bit 4
 * set, +$49 bit 7 and +$32 bit 0 cleared, +$CE = 0, state $1E, the
 * animation (+$C8 & 1) + $3E, X speed +$FF << 12, and by a random word's
 * bit 0 ($00F6B8) +$AA = $2000 and +$D0 = $0A (set) or +$AA = 0 and +$D0
 * = $50. Self then gets +$5E += $FFD80000, +$92 = 2, Z speed $FFFC0000
 * and +$DE bit 0 cleared. Its callers ($01CD36, $01D010, $01D03C,
 * $01D046) read no register it leaves (A0, D0).
 */
void sor2_kind14_split_twin(uint32_t self) {
    if (sor2_r8(self + OBJ_SPLIT) == 0u) return;
    sor2_w8(self + OBJ_SPLIT, 0u);
    const uint32_t twin = sor2_r32(self + OBJ_TWIN);
    sor2_twin_copy(twin, self);
    set8(twin + OBJ_FLAGS_1E, 0x10u);
    clr8(twin + OBJ_HIT, 0x80u);
    clr8(twin + OBJ_LINKED, 0x01u);
    sor2_w16(twin + OBJ_MOVE_CE, 0u);
    sor2_w16(twin + OBJ_STATE, 0x001Eu);
    sor2_w16(twin + OBJ_ANIM, (uint16_t)((sor2_r16(twin + OBJ_ANIM_C8) & 0x0001u) + 0x003Eu));
    sor2_w32(twin + OBJ_SPEED_X, own_speed(twin));
    if ((sor2_random() & 0x0001u) != 0u) {
        sor2_w32(twin + OBJ_SPEED_AA, 0x00002000u);
        sor2_w16(twin + OBJ_COUNT_D0, 0x000Au);
    } else {
        sor2_w32(twin + OBJ_SPEED_AA, 0u);
        sor2_w16(twin + OBJ_COUNT_D0, 0x0050u);
    }
    sor2_w32(self + OBJ_SPEED_5E, sor2_r32(self + OBJ_SPEED_5E) + 0xFFD80000u);
    sor2_w16(self + OBJ_FALL_92, 0x0002u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFC0000u);
    clr8(self + OBJ_FLAGS_DE, 0x01u);
}

/*
 * @inside $01CD36, the shared ending of $01CB80, $01CBDA, $01CC2C,
 * $01CCEE, $01CD88 and $01CE98 (reached by a branch).
 *
 * Split ($01D050), sound $0214, then self leaps: state $34, animation 4,
 * X speed $20000 (negated when facing right), Z speed $FFFD0000, +$5E =
 * $FFD80000 and +$DE bit 0 cleared.
 */
static void split_and_leap(uint32_t self) {
    sor2_kind14_split_twin(self);
    sor2_sound_request(SOUND_SPLIT);
    sor2_w16(self + OBJ_STATE, 0x0034u);
    set_anim(self, 0x0004u);
    sor2_w32(self + OBJ_SPEED_X, 0x00020000u);
    sor2_w32(self + OBJ_SPEED_Z, 0xFFFD0000u);
    sor2_w32(self + OBJ_SPEED_5E, 0xFFD80000u);
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    if (!faces_left(self)) sor2_w32(self + OBJ_SPEED_X, 0u - sor2_r32(self + OBJ_SPEED_X));
}

/*
 * @inside $01D1F8, the shared ending of $01CC2C, $01CE98 and others
 * (reached by a branch).
 *
 * Remove self and its linked object ($01D1D0), then the twin +$C0 and its
 * linked object, with A0 = self. Returns the A2 it leaves for the
 * dispatcher: what $01D1D0 returns for the twin (its linked object when
 * the twin's +$32 bit 0 was set, else self).
 */
static uint32_t remove_pair(uint32_t self) {
    (void)sor2_twin_remove(self, 0u); /* A0 is overwritten: no caller value matters */
    const uint32_t twin = sor2_r32(self + OBJ_TWIN);
    return sor2_twin_remove(twin, self);
}

/* The start of most of these states: the hit reaction ($00541A; taken:
 * the state returns at once) and the hit freeze ($01CFD0). */
static bool react(uint32_t self) {
    if (sor2_hit_reaction(self)) return true;
    sor2_twin_hit_freeze(self);
    return false;
}

/*
 * @routine $01CB80
 *
 * Kind $14 state $18: the pair walks in. After the hit reaction and
 * freeze, the X speed is $60000, +$40 takes it (negated facing right)
 * and the area move runs (clamped: split and leap, $01CD36). With the
 * screen X from -$58 to $198 (signed): state $2A and sound $0214. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind14_walk_in(uint32_t self) {
    if (react(self)) return;
    sor2_w32(self + OBJ_SPEED_X, 0x00060000u);
    set_move_x(self);
    if (sor2_move_in_area(self).clamped != 0u) { split_and_leap(self); return; }
    const int16_t x = screen_x(self);
    if (x < -0x58 || x > 0x0198) return;
    sor2_w16(self + OBJ_STATE, 0x002Au);
    sor2_sound_request(SOUND_SPLIT);
}

/*
 * @routine $01CBDA
 *
 * Kind $14 state $2A: the pair slows down. After the hit reaction and
 * freeze, +$40 takes the X speed (negated facing right) and the area
 * move runs (clamped: split and leap, $01CD36). Then the X speed loses
 * $4000; when it goes negative it is cleared, +$D0 = $1E, state $2C and
 * sound $0214. The dispatcher reads no register it leaves.
 */
void sor2_kind14_slow_down(uint32_t self) {
    if (react(self)) return;
    set_move_x(self);
    if (sor2_move_in_area(self).clamped != 0u) {
        split_and_leap(self);
        return;
    }
    const uint32_t v = sor2_r32(self + OBJ_SPEED_X) - 0x00004000u;
    sor2_w32(self + OBJ_SPEED_X, v);
    if ((v & 0x80000000u) == 0u) return;
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w16(self + OBJ_COUNT_D0, 0x001Eu);
    sor2_w16(self + OBJ_STATE, 0x002Cu);
    sor2_sound_request(SOUND_SPLIT);
}

/*
 * @routine $01CC2C
 *
 * Kind $14 state $2C: after the hit reaction and freeze, wait while +$D0
 * (decremented) is nonzero. Then +$40 takes the X speed (negated facing
 * right), which gains $10000 up to +$FF << 12 (unsigned). With the screen
 * X from -$50 up to $190 (signed, $190 excluded) it attacks; otherwise it
 * turns to the screen (facing left when off the left edge) and, when
 * +$CB is 1, the pair is removed ($01D1F8); else it faces its target
 * ($00F234: +$24 takes the target's when there is one), +$C8 keeps the
 * animation, the X speed is +$FF << 12, state $18, animation $30. Then
 * the attack ($01D56E, with D3.B the caller's `d3`, or the target's |dY|
 * after $00F234, $FF without one), and with +$40 nonzero the area move
 * (clamped: split and leap, $01CD36). Returns the A2 it leaves for the
 * dispatcher (self, except after $01D1F8); nothing else is read.
 */
uint32_t sor2_kind14_wait_turn(uint32_t self, uint8_t d3) {
    if (react(self)) return self;
    const uint16_t wait = sor2_r16(self + OBJ_COUNT_D0);
    if (wait != 0u) {
        sor2_w16(self + OBJ_COUNT_D0, (uint16_t)(wait - 1u));
        return self;
    }
    set_move_x(self);
    const uint32_t limit = own_speed(self);
    const uint32_t v = sor2_r32(self + OBJ_SPEED_X) + 0x00010000u;
    sor2_w32(self + OBJ_SPEED_X, v < limit ? v : limit);
    uint16_t left = 1u;
    const int16_t x = screen_x(self);
    bool turn = true;
    if (x >= -0x50) {
        if (x < 0x0190) {
            turn = false;
        } else {
            left = 0u;
        }
    }
    if (turn) {
        if (sor2_r8(self + OBJ_LEAVE) == 1u) return remove_pair(self);
        sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | left));
        const sor2_target_t t = sor2_pick_target(self);
        if (t.found) sor2_w32(self + OBJ_Y, sor2_r32(t.target + OBJ_Y));
        d3 = t.found ? (uint8_t)t.dy : 0xFFu;
        sor2_w16(self + OBJ_ANIM_C8, sor2_r16(self + OBJ_ANIM));
        sor2_w32(self + OBJ_SPEED_X, own_speed(self));
        sor2_w16(self + OBJ_STATE, 0x0018u);
        set_anim(self, 0x0030u);
    }
    sor2_twin_hit_test(self, d3);
    if (sor2_r32(self + OBJ_MOVE_X) == 0u) return self;
    if (sor2_move_in_area(self).clamped != 0u) split_and_leap(self);
    return self;
}

/*
 * @routine $01CCEE
 *
 * Kind $14 state $36: after the hit reaction, freeze and attack ($01D56E,
 * the caller's D3.B `d3`), +$40 takes the X speed (negated facing right).
 * With the screen X from $50 to $F0 (signed) the pair splits and leaps
 * ($01CD36); otherwise the area move runs (clamped: the same). The
 * dispatcher reads no register it leaves.
 */
void sor2_kind14_cross(uint32_t self, uint8_t d3) {
    if (react(self)) return;
    sor2_twin_hit_test(self, d3);
    set_move_x(self);
    const int16_t x = screen_x(self);
    if ((x >= 0x0050 && x <= 0x00F0) || sor2_move_in_area(self).clamped != 0u) split_and_leap(self);
}

/*
 * @routine $01CD88
 *
 * Kind $14 state $38: after the hit reaction, freeze and attack ($01D56E,
 * `d3`), +$40 takes the X speed (negated facing right) and the area move
 * runs (clamped: split and leap, $01CD36). With the screen X from 8 to
 * $138 (signed): sounds $0220 and $043D, state $3A, animation $44, and
 * when +$32 bit 0 was set (cleared here) the linked object +$34 is thrown
 * off: its +$32 bit 0 cleared, self's position +$20, +$24, +$1E bit 4
 * set, state 6, animation $14, X speed $FFFE0000, Z speed $FFFC0000,
 * spin +$78 $4000 (negated when $FFFC11 bit 0 is set), +$DE bit 0
 * cleared, X - $100000 (+ when self faces left, which also negates its X
 * speed and turns it left), +$5A = 0, +$5E = $FFB00000, +$02/+$06 from
 * +$20/+$24 and +$4C = $C8. The dispatcher reads no register it leaves.
 */
void sor2_kind14_throw_off(uint32_t self, uint8_t d3) {
    if (react(self)) return;
    sor2_twin_hit_test(self, d3);
    set_move_x(self);
    if (sor2_move_in_area(self).clamped != 0u) {
        split_and_leap(self);
        return;
    }
    const int16_t x = screen_x(self);
    if (x < 0x0008 || x > 0x0138) return;
    sor2_sound_request(0x0220u);
    sor2_sound_request(0x043Du);
    sor2_w16(self + OBJ_STATE, 0x003Au);
    set_anim(self, 0x0044u);
    const uint8_t linked = sor2_r8(self + OBJ_LINKED);
    sor2_w8(self + OBJ_LINKED, (uint8_t)(linked & ~0x01u));
    if ((linked & 0x01u) == 0u) return;
    const uint32_t obj = sor2_r32(self + OBJ_LINK);
    clr8(obj + OBJ_LINKED, 0x01u);
    sor2_w32(obj + OBJ_X, sor2_r32(self + OBJ_X));
    sor2_w32(obj + OBJ_Y, sor2_r32(self + OBJ_Y));
    set8(obj + OBJ_FLAGS_1E, 0x10u);
    sor2_w16(obj + OBJ_STATE, 0x0006u);
    sor2_w16(obj + OBJ_ANIM, 0x0014u);
    sor2_w32(obj + OBJ_SPEED_X, 0xFFFE0000u);
    sor2_w32(obj + OBJ_SPEED_Z, 0xFFFC0000u);
    sor2_w32(obj + OBJ_SPIN_78, 0x00004000u);
    if ((sor2_r8(STAGE_FLAGS) & 0x01u) != 0u) sor2_w32(obj + OBJ_SPIN_78, 0u - sor2_r32(obj + OBJ_SPIN_78));
    clr8(obj + OBJ_FLAGS_DE, 0x01u);
    uint32_t dx = 0xFFF00000u;
    if (faces_left(self)) {
        dx = 0u - dx;
        sor2_w32(obj + OBJ_SPEED_X, 0u - sor2_r32(obj + OBJ_SPEED_X));
        set8(obj + OBJ_FACING, 0x01u);
    }
    sor2_w32(obj + OBJ_X, sor2_r32(obj + OBJ_X) + dx);
    sor2_w32(obj + OBJ_SPEED_5A, 0u);
    sor2_w32(obj + OBJ_SPEED_5E, 0xFFB00000u);
    sor2_w32(obj + OBJ_POS_X, sor2_r32(obj + OBJ_X));
    sor2_w32(obj + OBJ_POS_Y, sor2_r32(obj + OBJ_Y));
    sor2_w16(obj + OBJ_TIMER_4C, 0x00C8u);
}

/*
 * @routine $01CE98
 *
 * Kind $14 state $3A: after the hit reaction, freeze and attack ($01D56E,
 * `d3`), +$40 takes the X speed (negated facing right) and the area move
 * runs (clamped: split and leap, $01CD36). Off the screen (screen X below
 * -$30 or above $170, signed) the pair is removed ($01D1F8). Returns the
 * A2 it leaves for the dispatcher (self, except after $01D1F8).
 */
uint32_t sor2_kind14_leave(uint32_t self, uint8_t d3) {
    if (react(self)) return self;
    sor2_twin_hit_test(self, d3);
    set_move_x(self);
    if (sor2_move_in_area(self).clamped != 0u) {
        split_and_leap(self);
        return self;
    }
    const int16_t x = screen_x(self);
    if (x < -0x30 || x > 0x0170) return remove_pair(self);
    return self;
}

/*
 * @routine $01CFEC
 *
 * Kind $14 state 4 (hit): before the pair splits (+$CA nonzero) it
 * splits ($01D050), +$49 bits 6 and 7 and +$48 are cleared, animation
 * $14, state $0A, and it is knocked down ($00E964); after, the hit reel
 * ($00E908). The dispatcher reads no register it leaves.
 */
void sor2_kind14_hit(uint32_t self) {
    if (sor2_r8(self + OBJ_SPLIT) == 0u) {
        sor2_enemy_hit_reel(self);
        return;
    }
    sor2_kind14_split_twin(self);
    clr8(self + OBJ_HIT, 0x40u);
    clr8(self + OBJ_HIT, 0x80u);
    sor2_w8(self + OBJ_FLAGS_48, 0u);
    set_anim(self, 0x0014u);
    sor2_w16(self + OBJ_STATE, 0x000Au);
    sor2_enemy_knocked_down(self);
}

/*
 * @routine $01CFF8
 *
 * Kind $14 state 6: split first when +$CA is nonzero ($01D050), then
 * defeated ($00E7E0). The dispatcher reads no register it leaves.
 */
void sor2_kind14_defeated(uint32_t self) {
    if (sor2_r8(self + OBJ_SPLIT) != 0u) sor2_kind14_split_twin(self); /* $01D03C */
    sor2_enemy_defeated(self);
}

/*
 * @routine $01D004
 *
 * Kind $14 state $0A: split first when +$CA is nonzero ($01D050), then
 * knocked down ($00E964). The dispatcher reads no register it leaves.
 */
void sor2_kind14_knocked_down(uint32_t self) {
    if (sor2_r8(self + OBJ_SPLIT) != 0u) sor2_kind14_split_twin(self); /* $01D046 */
    sor2_enemy_knocked_down(self);
}
