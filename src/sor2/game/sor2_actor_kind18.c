/*
 * Enemy kind $12 (18) (M2.2b): the handlers that the enemy dispatcher
 * ($00DD9E) reaches through its state table at $016350 (a long a state,
 * slot state / 2 - 1).
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0: faces left */
    OBJ_X = 0x20u,         /* word: the shadow's X */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 0: hit from the left; 4, 5: held, holding; 7: can be hit */
    OBJ_OFFSET_Y = 0x5Eu,  /* word: the height above the shadow */
    OBJ_HOLDING = 0x86u,   /* long: the object it holds */
    OBJ_HELD_BY = 0x8Au,   /* long: the object holding it */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_LEVEL = 0xDFu,     /* byte */
    OBJ_ODDS = 0xE0u,      /* five bytes: the move kinds' odds */
    CAMERA_X = 0xFFFFFC22u, /* word */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    ODDS_FACING = 0x016768u,  /* five odds when the target faces away (D1 bit 2) */
    ODDS_SAME = 0x01676Du,    /* five odds otherwise */
    LEAP_SOUND = 0x0434u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The byte at `base` plus a random number below the byte at `range` ($00F686). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/* $00F11A, $00F162, $00F1B4, $00F212: the tails of $00F0E0 that give
 * move kinds 0, 2, 4 and 6 (the enemy handlers jump into them). */
static void move0(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xE7u, 0xE6u));
}

static void move2(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 2u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xEEu, 0xEDu));
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + 0xECu));
}

static void move4(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 4u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xF7u, 0xF6u));
    sor2_w16(self + OBJ_MOVE_D4, sor2_random_below(2u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF5u, 0xF4u));
}

static void move6(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 6u);
    sor2_w16(self + OBJ_MOVE_D6, 0x18u);
    sor2_w16(self + OBJ_MOVE_D0, 0x1Eu);
    sor2_w16(self + OBJ_MOVE_D4, (uint16_t)(sor2_random_below(3u) - 1u));
}

/* $00F088: with no player to go for, face the middle of the screen and
 * walk (move kind 1, way 2 from the left edge, 6 from the right) or, on
 * the screen, draw kind 0 (5 in 8 by the random byte) or 1. */
static void wander(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    const uint16_t left = x > 0xA0 ? 0u : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | left));
    if (x < 0) {
        sor2_enemy_move1(self);
        sor2_w16(self + OBJ_MOVE_D2, 2u);
    } else if (x > 0x140) {
        sor2_enemy_move1(self);
        sor2_w16(self + OBJ_MOVE_D2, 6u);
    } else if ((uint8_t)sor2_random() < 0xA0u) {
        move0(self);
    } else {
        sor2_enemy_move1(self);
    }
}

/* $016926: walk past the target for a while (move kind 9). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 9u);
    sor2_w16(self + OBJ_MOVE_D6, 8u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x19u));
}

/* $016772: odds by whether the target faces away, then $00F0E0. */
static void choose_by_odds(uint32_t self, const sor2_target_t *t) {
    const uint8_t *odds = sor2_data((t->dirs & 4u) != 0u ? ODDS_FACING : ODDS_SAME, 5u);
    for (uint32_t i = 0u; i < 5u; i++) sor2_w8(self + OBJ_ODDS + i, odds[i]);
    (void)sor2_enemy_choose_move(self);
}

/* $0167F2: from level 5 (+$DF), leap at the target (state $1E). */
static void leap_or_walk_past(uint32_t self, const sor2_target_t *t) {
    if (sor2_r8(self + OBJ_LEVEL) < 5u) {
        walk_past(self, t);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    uint32_t vx = 0x00040000u, vz = 0xFFFFE000u;
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
        vx = (uint32_t)-vx;
        vz = (uint32_t)-vz;
    }
    sor2_w32(self + OBJ_SPEED_X, vx);
    sor2_w32(self + OBJ_SPEED_Z, vz);
    set_anim(self, 0x36u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_sound_request(LEAP_SOUND);
}

/* $016846 onward: next to a target that can be held, grab it. */
static void grab(uint32_t self, uint32_t target) {
    clr8(target + OBJ_FLAGS_49, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) set8(target + OBJ_FLAGS_49, 0x01u);
    set8(self + OBJ_FLAGS_49, 0x20u);
    set8(target + OBJ_FLAGS_49, 0x10u);
    clr8(self + OBJ_FLAGS_49, 0x80u);
    clr8(target + OBJ_FLAGS_49, 0x80u);
    sor2_w32(self + OBJ_HOLDING, target);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w32(target + OBJ_HELD_BY, self);
    sor2_w32(target + OBJ_HOLDING, 0u);
    set_anim(target, 0x0Cu);
    sor2_w16(target + OBJ_STATE, 0x0Cu);
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (x <= 0x38) {
        clr8(self + OBJ_FACING, 0x01u);
        sor2_w16(target + OBJ_X, (uint16_t)(sor2_r16(target + OBJ_X) - 0x18u));
    } else if (x >= 0x108) {
        set8(self + OBJ_FACING, 0x01u);
        sor2_w16(target + OBJ_X, (uint16_t)(sor2_r16(target + OBJ_X) + 0x18u));
    }
    const uint16_t face = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) ^ 0x01u);
    sor2_w16(target + OBJ_ANIM, (uint16_t)((sor2_r16(target + OBJ_ANIM) & 0xFFFEu) | face));
    sor2_w16(self + OBJ_MOVE_D0, 0x0Eu);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $016752: a target that can be hit (+$49 bit 7) and is within $A0 across. */
static void near_target(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        choose_by_odds(self, t);
    } else if (t->dx < 0xA0u) {
        /* $016792 */
        if (sor2_r16(t->target + OBJ_OFFSET_Y) == 0u) {
            if (sor2_r16(t->target + OBJ_ANIM) < 0x30u && t->dx <= 0x32u) {
                if (sor2_random() >= 0x3000u) {
                    choose_by_odds(self, t);
                } else {
                    sor2_w16(self + OBJ_MOVE, 8u);
                    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFFu, 0xFEu));
                }
                return;
            }
            if (sor2_off_screen_x(self)) {
                move4(self);
            } else if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFCu)) {
                walk_past(self, t);
            } else {
                leap_or_walk_past(self, t);
            }
        } else if (sor2_off_screen_x(self)) {
            move4(self);
        } else {
            leap_or_walk_past(self, t);
        }
    } else {
        walk_past(self, t);
    }
}

/* $016722: decide anew from where the target ($00F342) is. */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        move0(self);
        return;
    }
    if (t.dist >= 0x18u) {
        if (t.dist > 0xA0u) {
            move6(self);
            return;
        }
        if (t.dy > 7u) {
            choose_by_odds(self, &t);
            return;
        }
        if (t.dx >= 0x14u) {
            if ((t.dirs & 4u) == 0u) {
                move2(self);
                return;
            }
            near_target(self, &t);
            return;
        }
    }
    /* $016846: close; grab a target that can be hit, is not held or
     * holding and stands on the ground, by the odds +$FD. */
    const uint8_t f = sor2_r8(t.target + OBJ_FLAGS_49);
    if ((f & 0x80u) == 0u || (f & 0x30u) != 0u || sor2_r16(t.target + OBJ_OFFSET_Y) != 0u) {
        near_target(self, &t);
        return;
    }
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFDu)) {
        walk_past(self, &t);
        return;
    }
    grab(self, t.target);
}

/* $016660: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $016644: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $0166EC: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $0166BE: while walking, a target that can be hit and is close (dX + dY
 * below $16), or faces away and is level (dY at most 6) within $A0
 * across, makes it decide anew. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u &&
        ((uint16_t)(t->dx + t->dy) < 0x16u ||
         ((t->dirs & 4u) != 0u && t->dy <= 6u && t->dx < 0xA0u))) {
        decide(self);
        return;
    }
    walk(self);
}

/* $0165CA: the move kind +$CE's code (the word offsets at $0165D8). */
static void by_move(uint32_t self, const sor2_target_t *t) {
    for (;;) {
        const uint16_t move = sor2_r16(self + OBJ_MOVE);
        switch (move) {
        case 0u:
            stand(self);
            return;
        case 1u:
            check(self, t);
            return;
        case 2u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, t);
            return;
        case 3u: {
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            check(self, t);
            return;
        }
        case 4u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, t);
            return;
        case 5u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            return;
        case 6u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self);
            return;
        case 7u:
            /* $0165EC: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u: {
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w8(self + OBJ_FACING, (uint8_t)(sor2_r8(self + OBJ_FACING) ^ 0x01u));
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x18u);
            set_anim(self, 0x34u);
            return;
        }
        case 9u:
            walk(self);
            return;
        default:
            /* The original reads an offset past its ten-entry table. */
            sor2_outside_slice(0x0165D6u);
            return;
        }
    }
}

/*
 * @routine $0165B2
 *
 * State 2 of kind $12 (table $016350), walking about: the hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). With a
 * target ($00F342, strict) it faces it every eighth frame ($00F06A) and
 * runs its move kind +$CE: 0 stand, 1 walk and check, 2 to 4 a way to
 * the target ($00F496, $00F5B2 with base +$D4, $00F520 with +$D4) then
 * walk and check, 5 and 6 a way from it or turned by +$D4 then walk, 7
 * kind 5 ($00F1E8) and a new pick ($00F234) then kind 5's code, 8 count
 * down then turn round (state $18), 9 walk. Walking and standing count
 * +$D0 down and decide anew below zero ($016722: from the strict
 * target's distances, a move kind from $00F0E0's tails, the odds at
 * $016768 or $01676D and $00F0E0, a leap (state $1E, sound $0434) or a
 * grab of the target (state $0C for it, then $00552C)). Without a strict
 * target it goes for any ($00F234: faces it, +$D0 2, a way at distance
 * $78 by $00F5B2, then walk), or with none walks about ($00F088) unless
 * its move kind is 0 (stand) or 1 (walk) and +$D0 is not 1. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind18_walk_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        by_move(self, &t);
        return;
    }
    const sor2_target_t any = sor2_pick_target(self);
    if (any.found) {
        sor2_face_target_every8(self, any.dirs);
        sor2_w16(self + OBJ_MOVE_D0, 2u);
        const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x78u);
        if (!so.found || (so.way & 0x8000u) != 0u) {
            stand(self);
            return;
        }
        sor2_w16(self + OBJ_MOVE_D2, so.way);
        sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
        walk(self);
        return;
    }
    if (sor2_r16(self + OBJ_MOVE_D0) != 1u) {
        const uint16_t move = sor2_r16(self + OBJ_MOVE);
        if (move == 0u) {
            stand(self);
            return;
        }
        if (move == 1u) {
            walk(self);
            return;
        }
    }
    wander(self);
}
