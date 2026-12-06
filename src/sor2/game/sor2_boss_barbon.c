/*
 * Barbon, the Stage 1 boss (enemy kind $0E), M2.2b: the handlers of his
 * state table at $014DB2, which the enemy pass ($00DD8A) indexes by the
 * state word +$00 (state 2 is the first long). They are data-pointer
 * entries: the pass calls them through the table (JSR (A0)) with the
 * object in A2, and reads no register or flag they leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,    /* word: the state, an index into the state table */
    OBJ_ANIM = 0x0Eu,     /* word: the animation; bit 0: faces left */
    OBJ_FACING = 0x0Fu,   /* byte: bit 0 of the animation */
    OBJ_ANIM_ID = 0x10u,  /* word: the animation shown ($FFFF: restart) */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation has ended */
    OBJ_X = 0x20u,        /* word: the shadow X */
    OBJ_SPEED_KEEP = 0x2Au, /* long: the slide's speed, slowing */
    OBJ_SPEED_X = 0x40u,  /* long */
    OBJ_SPEED_Y = 0x44u,  /* long */
    OBJ_FLAGS_48 = 0x48u, /* byte */
    OBJ_COUNT_50 = 0x50u, /* word: counts down to 0 */
    OBJ_FLAGS_49 = 0x49u, /* byte: bit 7 can be grabbed, 4 held, 5 holding, 6, 2 hit */
    OBJ_GRAB = 0x5Eu,     /* word: nonzero, the player cannot be grabbed */
    OBJ_HELD = 0x86u,     /* long: the object held */
    OBJ_HOLDER = 0x8Au,   /* long: the object holding */
    OBJ_ANGRY = 0xC0u,    /* byte */
    OBJ_MOVE = 0xCEu,     /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,  /* word: the move's count down */
    OBJ_MOVE_D2 = 0xD2u,  /* word: the way to go */
    OBJ_MOVE_D4 = 0xD4u,
    OBJ_MOVE_D6 = 0xD6u,  /* word: the walk speed */
    OBJ_FLAGS_DE = 0xDEu, /* byte */
    OBJ_GRAB_ODDS = 0xFCu, /* byte: a grab when the random byte is below it */
    OBJ_SLIDE_ODDS = 0xFDu, /* byte */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    CAMERA_X = 0xFFFFFC22u,    /* word */
    SOUND_BARBON = 0x074Du,
    SOUND_THROW = 0x0233u,
};

static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}

static void set_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | m)); }
static void clear_bit8(uint32_t addr, uint8_t m) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & (uint8_t)~m)); }

/* $015174: walk a step at speed +$D6 the way +$D2 ($00EFA0, D3.W = 4). */
static void walk(uint32_t self) { (void)sor2_enemy_walk_step(self, 4u); }

/* $015278: with the move's count run out, the next move from where the
 * target ($00F342) stands. */
static void next_move(uint32_t self);

/* $0150D4: stand still. */
static void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
}

/* $0150F0: count the move down (+$D0); past 0, the next move. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) next_move(self);
}

/* $01514E: close in on a target that can be grabbed, else walk. */
static void close_in(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u) {
        if ((uint16_t)(t->dx + t->dy) < 0x1Eu) {
            next_move(self);
            return;
        }
        if (t->dy <= 6u && t->dx < 0x3Cu) {
            next_move(self);
            return;
        }
    }
    walk(self);
    count_down(self);
}

/* $0151C6-$0151CA, $0151E6-$01520A: the run-up ends; the charge (state
 * $16, animation $3A) with Barbon's shout. */
static void charge(uint32_t self, uint16_t count) {
    sor2_w16(self + OBJ_MOVE_D0, count);
    sor2_w16(self + OBJ_STATE, 0x16u);
    set_anim(self, 0x3Au);
    sor2_sound_request(SOUND_BARBON);
}

/* $015242: the dash (state $1E, animation $3E) at X speed -$20 (+$20
 * facing left). */
static void dash(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    uint32_t speed = 0xFFE00000u;
    if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) speed = 0u - speed;
    sor2_w32(self + OBJ_SPEED_X, speed);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    set_anim(self, 0x3Eu);
}

/* $0152A0: a target in reach across (bit 7 of its +$49: it can be
 * grabbed): the guard or a close move ($0152F6), punch (+$CE = $0B) or combo (+$CE = $0C). */
static void attack_from(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t->dx < 0x3Eu) {
        if ((t->dirs & 4u) != 0u && sor2_r16(t->target + OBJ_ANIM) >= 0x30u) {
            set_bit8(self + OBJ_FLAGS_48, 1u);
            sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x19u) + 0x0Fu));
            set_anim(self, 0x1Cu);
            sor2_w16(self + OBJ_STATE, 0x2Au);
            return;
        }
        if (sor2_r16(t->target + OBJ_GRAB) != 0u) {
            sor2_w16(self + OBJ_MOVE, 0x0Au);
            return;
        }
        sor2_w16(self + OBJ_MOVE, 8u);
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(4u) + 2u));
        return;
    }
    if (t->dx < 0x4Au) {
        sor2_w16(self + OBJ_MOVE, 0x0Bu);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0x0Cu);
    sor2_w16(self + OBJ_MOVE_D6, 0x15u);
    uint16_t way = t->dirs;
    if (t->dy <= 1u) way = sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((way & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $01535A: a target up close: grab it, when it can be grabbed and the
 * random byte is below +$FC; else move kind 3 ($00F182). */
static void grab_or_attack(uint32_t self, const sor2_target_t *t) {
    const uint32_t p = t->target;
    const uint8_t f = sor2_r8(p + OBJ_FLAGS_49);
    if ((f & 0x80u) == 0u || (f & 0x10u) != 0u || (f & 0x20u) != 0u || sor2_r16(p + OBJ_GRAB) != 0u) {
        attack_from(self, t);
        return;
    }
    if ((uint8_t)sor2_random() >= sor2_r8(self + OBJ_GRAB_ODDS)) {
        sor2_enemy_move3(self);
        return;
    }
    clear_bit8(p + OBJ_FLAGS_49, 1u);
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) set_bit8(p + OBJ_FLAGS_49, 1u);
    set_bit8(self + OBJ_FLAGS_49, 0x20u);
    set_bit8(p + OBJ_FLAGS_49, 0x10u);
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    clear_bit8(p + OBJ_FLAGS_49, 0x80u);
    sor2_w32(self + OBJ_HELD, p);
    sor2_w32(self + OBJ_HOLDER, 0u);
    sor2_w32(p + OBJ_HOLDER, self);
    sor2_w32(p + OBJ_HELD, 0u);
    set_anim(p, 0x0Cu);
    sor2_w16(p + OBJ_STATE, 0x0Cu);
    const int16_t on_screen = (int16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (on_screen <= 0x38) {
        clear_bit8(self + OBJ_FACING, 1u);
        sor2_w16(p + OBJ_X, (uint16_t)(sor2_r16(p + OBJ_X) - 0x18u));
    } else if (on_screen >= 0x108) {
        set_bit8(self + OBJ_FACING, 1u);
        sor2_w16(p + OBJ_X, (uint16_t)(sor2_r16(p + OBJ_X) + 0x18u));
    }
    const uint16_t away = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
    sor2_w16(p + OBJ_ANIM, (uint16_t)((sor2_r16(p + OBJ_ANIM) & 0xFFFEu) | away));
    sor2_w16(self + OBJ_MOVE_D0, 0x0Eu);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

static void next_move(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist < 0x20u) {
        grab_or_attack(self, &t);
        return;
    }
    if (t.dist > 0xA0u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dy > 7u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx < 0x14u) {
        grab_or_attack(self, &t);
        return;
    }
    attack_from(self, &t);
}

/* $015180, $0151CC, $01520C: in reach across ($3D, $4A) and depth (7)
 * the move goes on; out of it, a new move ($00F0E0). */
static bool out_of_reach(const sor2_target_t *t, uint16_t across) {
    return t->dy > 7u || t->dx > across;
}

/*
 * @routine $015058
 *
 * Barbon's state 2 (fighting), `self` (A2): a hit or hold reaction
 * ($00541A, $00552C) when one is taken; else, with a target in reach
 * ($00F342), face it every eighth frame ($00F06A) and go on with the move
 * kind +$CE (a jump table of 13 at $01507E): stand (0), close in (1-4),
 * walk off (5-6), walk away (7, after kind 5 and $00F234), the run-up to
 * the charge (8, 9), the punch or dash (10, 11), or walk (12); the move's
 * count +$D0 run out, the next move from where the target stands. With no
 * target in reach, the nearest player ($00F234) sets a stand-off walk
 * ($00F5B2, base $80). The dispatcher reads nothing it leaves.
 */
void sor2_barbon_fight(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        const sor2_target_t any = sor2_pick_target(self);
        if (any.found) {
            sor2_face_target_every8(self, any.dirs);
            sor2_w16(self + OBJ_MOVE_D0, 2u);
            const sor2_stand_off_t s = sor2_enemy_stand_off(self, 0x80u);
            if (s.found && (s.way & 0x8000u) == 0u) {
                sor2_w16(self + OBJ_MOVE_D2, s.way);
                sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
                walk(self);
                count_down(self);
                return;
            }
        }
        stand(self);
        count_down(self);
        return;
    }
    sor2_face_target_every8(self, t.dirs);
    for (;;) {
        switch (sor2_r16(self + OBJ_MOVE)) {
        case 0u:
            stand(self);
            count_down(self);
            return;
        case 1u:
            close_in(self, &t);
            return;
        case 2u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            close_in(self, &t);
            return;
        case 3u: {
            const sor2_stand_off_t s = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!s.found || (s.way & 0x8000u) != 0u) {
                stand(self);
                count_down(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, s.way);
            close_in(self, &t);
            return;
        }
        case 4u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            close_in(self, &t);
            return;
        case 5u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            count_down(self);
            return;
        case 6u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self);
            count_down(self);
            return;
        case 7u:
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u: {
            if (out_of_reach(&t, 0x3Du)) {
                (void)sor2_enemy_choose_move(self);
                return;
            }
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
            charge(self, (uint16_t)(sor2_random_below(8u) + 4u));
            return;
        }
        case 9u: {
            if (out_of_reach(&t, 0x3Du)) {
                (void)sor2_enemy_choose_move(self);
                return;
            }
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
            charge(self, 0u);
            return;
        }
        case 10u:
            if (out_of_reach(&t, 0x4Au)) {
                (void)sor2_enemy_choose_move(self);
                return;
            }
            if (t.dx > 0x36u) {
                dash(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE, 7u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x18u);
            set_anim(self, 0x3Cu);
            return;
        case 11u:
            dash(self);
            return;
        case 12u:
            walk(self);
            count_down(self);
            return;
        default:
            /* The table has 13 words; a kind past it jumps through code
             * as data, which no route reaches. */
            sor2_outside_slice(0x01507Cu);
            return;
        }
    }
}

/*
 * @routine $01543C
 *
 * Barbon's state $24, `self` (A2): walk right two pixels a frame (shadow
 * X +$20) until $0630, then out of play: state 0, +$49 and +$1E cleared.
 */
void sor2_barbon_walk_right(uint32_t self) {
    if (sor2_r16(self + OBJ_X) < 0x0630u) {
        sor2_w16(self + OBJ_X, (uint16_t)(sor2_r16(self + OBJ_X) + 2u));
        return;
    }
    sor2_w16(self + OBJ_STATE, 0u);
    sor2_w8(self + OBJ_FLAGS_49, 0u);
    sor2_w8(self + OBJ_FRAME_END, 0u);
}

/*
 * @routine $01562A
 *
 * Barbon's state $1E (the dash, set by $015058), `self` (A2): a hit or
 * hold reaction ($00541A, $00552C) when one is taken. On the dash's
 * frame 3 (+$18) at its first tick (+$16 = 1) the X speed +$40 becomes
 * $20 (-$20 facing left). When the animation ends (bit 0 of +$1E) he
 * stands (state 2, animation 0); until then the dash hits ($004FB2 with
 * `d3`, the dispatcher's D3.B, which it passes down to $0048E6).
 */
void sor2_barbon_dash(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (sor2_r16(self + 0x18u) == 3u && sor2_r16(self + 0x16u) == 1u) {
        uint32_t speed = 0x00200000u;
        if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) speed = 0u - speed;
        sor2_w32(self + OBJ_SPEED_X, speed);
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        return;
    }
    sor2_enemy_hit_test(self, d3);
}

/*
 * @routine $01572E
 *
 * Barbon's state 4 (reeling from a hit), `self` (A2). The first tick
 * (+$C0 clear) and not held (bit 4 of +$49), the random byte ($00F6B8)
 * below +$FD starts his guard, pushed back (bit 0 of +$48, slide speed +$2A =
 * $3_0000, animation $1C, state $28). Otherwise +$C0 = $FF and a hit
 * reaction ($00541A), then a hold reaction ($00552C) from animation $12
 * on, when taken. Held (bit 7 of +$48): animation $0C, state $0C. At the
 * animation's end (bit 0 of +$1E) +$C0 is cleared: held (bit 4 of +$49)
 * as before, else he stands (animation 0, state 2).
 */
void sor2_barbon_reel(uint32_t self) {
    if (sor2_r8(self + OBJ_ANGRY) == 0u && (sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u &&
        (uint8_t)sor2_random() < sor2_r8(self + OBJ_SLIDE_ODDS)) {
        set_bit8(self + OBJ_FLAGS_48, 1u);
        sor2_w32(self + OBJ_SPEED_KEEP, 0x00030000u);
        set_anim(self, 0x1Cu);
        sor2_w16(self + OBJ_STATE, 0x28u);
        return;
    }
    sor2_w8(self + OBJ_ANGRY, 0xFFu);
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_ANIM) >= 0x12u && sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
        sor2_w8(self + OBJ_ANGRY, 0u);
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
            set_anim(self, 0u);
            sor2_w16(self + OBJ_STATE, 2u);
            return;
        }
    }
    set_anim(self, 0x0Cu);
    sor2_w16(self + OBJ_STATE, 0x0Cu);
}

/*
 * @routine $0157CA
 *
 * Barbon's state $28 (pushed back while guarding, animation $1C), `self` (A2): bit 6 of +$49 cleared.
 * Until the animation ends (bit 0 of +$1E) the X speed +$40 is the slide
 * speed +$2A (negated facing left), which slows by $7000 a tick to 0. At
 * the end he stands: animation 0, state 2, bit 0 of +$48 cleared, move
 * kind 7 (+$CE) with +$D0 = 0, and +$2A = 0.
 */
void sor2_barbon_guard_slide(uint32_t self) {
    clear_bit8(self + OBJ_FLAGS_49, 0x40u);
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) != 0u) {
        set_anim(self, 0u);
        sor2_w16(self + OBJ_STATE, 2u);
        clear_bit8(self + OBJ_FLAGS_48, 1u);
        sor2_w16(self + OBJ_MOVE, 7u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w32(self + OBJ_SPEED_KEEP, 0u);
        return;
    }
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_KEEP);
    sor2_w32(self + OBJ_SPEED_X, speed);
    const uint32_t slower = speed - 0x7000u;
    sor2_w32(self + OBJ_SPEED_KEEP, (slower & 0x80000000u) != 0u ? 0u : slower);
    if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) sor2_w32(self + OBJ_SPEED_X, 0u - speed);
}

/*
 * @routine $015826
 *
 * Barbon's state $2A (guarding, animation $1C; set by $015058 against a
 * target facing him in an attack animation, $30 and up), `self` (A2): bits 6 and
 * 2 (hit) of +$49 cleared. Hit: pushed back (+$2A = $3_0000, +$10 =
 * $FFFF, animation $1C, state $28). Else the count +$D0 goes down; past
 * 0 he stands (bit 0 of +$48 cleared, move kind 7 with +$D0 = 0,
 * animation 0, state 2).
 */
void sor2_barbon_guard(uint32_t self) {
    clear_bit8(self + OBJ_FLAGS_49, 0x40u);
    const bool hit = (sor2_r8(self + OBJ_FLAGS_49) & 0x04u) != 0u;
    clear_bit8(self + OBJ_FLAGS_49, 0x04u);
    if (hit) {
        sor2_w32(self + OBJ_SPEED_KEEP, 0x00030000u);
        sor2_w16(self + OBJ_ANIM_ID, 0xFFFFu);
        set_anim(self, 0x1Cu);
        sor2_w16(self + OBJ_STATE, 0x28u);
        return;
    }
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) == 0u) return;
    clear_bit8(self + OBJ_FLAGS_48, 1u);
    sor2_w16(self + OBJ_MOVE, 7u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $01559C
 *
 * One more piece of what Barbon breaks in state $26 ($0154A8 makes seven
 * in a loop): an effect slot ($00E356, its C not tested: with none free
 * the slot is $FFFC00), kind $4A, tiles $252A, +$10 = $FFFF, +$1E = $1C,
 * state `state` (D3.W); the speeds `vx`, `vy` (D4, D5) to the table at
 * `speeds` (A4) and +4; the drawn position `anchor`'s (A5) shadow (+$20,
 * +$24 longs) plus `dx`, `dy` (D0, D1); the animation `frame` * 2 (D2.W).
 * The previous piece `prev` (A1) links to it (+$1F = its slot number from
 * $FFFA00, $20 bytes a slot). Returns the new piece (A1), the only
 * register its caller reads (it reloads D0-D2).
 */
uint32_t sor2_barbon_piece(uint32_t prev, uint32_t anchor, uint32_t speeds, uint32_t dx, uint32_t dy, uint16_t frame,
                           uint16_t state, uint32_t vx, uint32_t vy) {
    const uint32_t obj = sor2_take_effect_slot().obj;
    sor2_w16(obj + 0x0Cu, 0x004Au);
    sor2_w16(obj + 0x0Au, 0x252Au);
    sor2_w16(obj + OBJ_ANIM_ID, 0xFFFFu);
    sor2_w8(obj + OBJ_FRAME_END, 0x1Cu);
    sor2_w16(obj + OBJ_STATE, state);
    sor2_w32(speeds, vx);
    sor2_w32(speeds + 4u, vy);
    sor2_w32(obj + 0x02u, sor2_r32(anchor + OBJ_X));
    sor2_w32(obj + 0x06u, sor2_r32(anchor + 0x24u));
    sor2_w32(obj + 0x02u, sor2_r32(obj + 0x02u) + dx);
    sor2_w32(obj + 0x06u, sor2_r32(obj + 0x06u) + dy);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)(frame * 2u));
    sor2_w8(prev + 0x1Fu, (uint8_t)((uint16_t)(obj - 0xFFFFFA00u) >> 5));
    return obj;
}

/*
 * @routine $01543A
 *
 * Barbon's state $22: nothing (the RTS that ends $015058's code, which
 * his state table also names).
 */
void sor2_barbon_idle(uint32_t self) { (void)self; }

/*
 * @routine $015458
 *
 * Barbon's state $2C (waiting at the bar), `self` (A2): once $FFFC3C is
 * below $8000, or he is on screen up to X $130 (camera X $FFFC22 + shadow
 * X) with a player within $58 across ($00F234), he breaks out: animation
 * 6, state $26 ($0154A8), +$CE and +$D0 cleared, and the sound $0211.
 */
void sor2_barbon_wait(uint32_t self) {
    if (sor2_r16(0xFFFFFC3Cu) >= 0x8000u) {
        if ((int16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X)) > 0x130) return;
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > 0x58u) return;
    }
    set_anim(self, 6u);
    sor2_w16(self + OBJ_STATE, 0x26u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_sound_request(0x0211u);
}

/*
 * @routine $0154A8
 *
 * Barbon's state $26 (breaking out, from $015458), `self` (A2): on tick
 * +$16 1, frame 5, with seven effect slots free ($00E390) and an item
 * object free ($010F6C), the bar breaks: the item (state 2, kind $4A,
 * tiles $252A, +$10 = $FFFF, +$49, +$1E, +$48 0, +$3A = $28) at his
 * shadow one line lower (+$20, +$24 + 1; drawn +$02, +$06 the same; air
 * speed +$5A and height +$5E 0) and seven pieces after it ($01559C, from
 * the table at $0155F2: X, Y offsets << 16, speeds << 12, the speeds to
 * $FFA900 on, 8 bytes a piece; frames 0 to 6, state 2), the last one
 * ending the chain (+$1F = $FF). Without the slots the tick +$16 moves on
 * instead. At the animation's end (bit 0 of +$1E) he fights: animation 0,
 * state 2, bit 0 of +$DE cleared, bit 7 of +$49 set (can be hit).
 */
void sor2_barbon_break_out(uint32_t self) {
    if (sor2_r16(self + 0x16u) == 1u && sor2_r16(self + 0x18u) == 5u) {
        const sor2_slot_t item = sor2_count_free_effects() >= 7u ? sor2_take_item_slot() : (sor2_slot_t){false, 0u};
        if (!item.found) {
            sor2_w16(self + 0x16u, (uint16_t)(sor2_r16(self + 0x16u) + 1u));
        } else {
            const uint32_t bar = item.obj;
            sor2_w16(bar + OBJ_STATE, 2u);
            sor2_w16(bar + 0x0Cu, 0x004Au);
            sor2_w16(bar + 0x0Au, 0x252Au);
            sor2_w16(bar + OBJ_ANIM_ID, 0xFFFFu);
            sor2_w8(bar + 0x49u, 0u);
            sor2_w8(bar + OBJ_FRAME_END, 0u);
            sor2_w8(bar + 0x48u, 0u);
            sor2_w16(bar + 0x3Au, 0x0028u);
            sor2_w32(bar + OBJ_X, sor2_r32(self + OBJ_X));
            sor2_w32(bar + 0x24u, sor2_r32(self + 0x24u));
            sor2_w16(bar + 0x24u, (uint16_t)(sor2_r16(bar + 0x24u) + 1u));
            sor2_w32(bar + 0x02u, sor2_r32(bar + OBJ_X));
            sor2_w32(bar + 0x06u, sor2_r32(bar + 0x24u));
            sor2_w32(bar + 0x5Au, 0u);
            sor2_w32(bar + 0x5Eu, 0u);
            const uint8_t *row = sor2_data(0x000155F2u, 7u * 8u);
            uint32_t piece = bar;
            for (uint16_t i = 0u; i < 7u; i++, row += 8) {
                const uint32_t dx = (uint32_t)sor2_be16(row) << 16;
                const uint32_t dy = (uint32_t)sor2_be16(row + 2) << 16;
                const uint32_t vx = (uint32_t)(int32_t)(int16_t)sor2_be16(row + 4) << 12;
                const uint32_t vy = (uint32_t)(int32_t)(int16_t)sor2_be16(row + 6) << 12;
                piece = sor2_barbon_piece(piece, bar, 0xFFFFA900u + i * 8u, dx, dy, i, 2u, vx, vy);
            }
            sor2_w8(piece + 0x1Fu, 0xFFu);
        }
    }
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
    clear_bit8(self + 0xDEu, 1u);
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
}

/* $015700, the end of a hold (shared by $015682 and $0156DC): +$49 bit 7
 * set and bits 4 and 5 cleared, +$CE and +$D0 cleared, animation 0
 * (keeping the facing), state 2. */
static void hold_over(uint32_t self) {
    set_bit8(self + OBJ_FLAGS_49, 0x80u);
    clear_bit8(self + OBJ_FLAGS_49, 0x10u);
    clear_bit8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/* Clear bit `m` of the byte at `addr`; true when it was set (BCLR, BNE). */
static bool take_bit8(uint32_t addr, uint8_t m) {
    const uint8_t v = sor2_r8(addr);
    sor2_w8(addr, (uint8_t)(v & (uint8_t)~m));
    return (v & m) != 0u;
}

/*
 * @routine $015682
 *
 * Barbon's state $1A, holding the object +$86, `self` (A2): animation
 * $30 (keeping the facing), and the count +$D0 goes down. At 0: when he
 * still holds (bit 5 of +$49, cleared) and it is still held (its bit 4,
 * cleared), he throws it (+$DE bit 0 set, his +$49 bit 7 cleared, its
 * +$48 bit 7 set and +$49 bit 7 cleared, state $20, sound $0233);
 * otherwise the hold is over ($015700). The dispatcher reads no register
 * it leaves.
 */
void sor2_barbon_hold(uint32_t self) {
    set_anim(self, 0x30u);
    const uint16_t count = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, count);
    if (count != 0u) return;
    const uint32_t held = sor2_r32(self + OBJ_HELD);
    if (!take_bit8(self + OBJ_FLAGS_49, 0x20u) || !take_bit8(held + OBJ_FLAGS_49, 0x10u)) {
        hold_over(self);
        return;
    }
    set_bit8(self + OBJ_FLAGS_DE, 0x01u);
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    set_bit8(held + OBJ_FLAGS_48, 0x80u);
    clear_bit8(held + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x20u);
    sor2_sound_request(SOUND_THROW);
}

/*
 * @routine $0156DC
 *
 * Barbon's state $20, the throw, `self` (A2): +$49 bit 7 cleared; at the
 * animation's end (bit 0 of +$1E) +$50 = $1E, +$DE bit 0 cleared, his
 * facing flipped, and the hold over ($015700). The dispatcher reads no
 * register it leaves.
 */
void sor2_barbon_throw(uint32_t self) {
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return;
    sor2_w16(self + OBJ_COUNT_50, 0x1Eu);
    clear_bit8(self + OBJ_FLAGS_DE, 0x01u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    hold_over(self);
}
