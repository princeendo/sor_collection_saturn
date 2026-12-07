/*
 * Enemy kind $32 (M2.2c): its walking state, which the enemy dispatcher
 * ($00DD9E) reaches through the kind's state table at $01F626 (a long a
 * state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,  /* bit 0 */
    OBJ_FLAGS_49 = 0x49u,  /* bit 0 hit from the left, 4 held, 5 holding, 7 can be hit */
    OBJ_50 = 0x50u,        /* word: nonzero: busy */
    OBJ_OFFSET_Y = 0x5Eu,  /* word: the height above the shadow */
    OBJ_HOLDING = 0x86u,   /* long: the object it holds */
    OBJ_HELD_BY = 0x8Au,   /* long: the object holding it */
    OBJ_C8 = 0xC8u,        /* byte: a copy of +$FE */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_HOLD_TIME = 0xFEu, /* byte: +$D0 after a grab */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    STAND_OFF = 0x80u,     /* $00F5B2's base without a strict target */
    WALK_ANIM = 0x46u,
    CHARGE_SOUND = 0x074Cu,
    LEAP_SOUND = 0x074Du,
    DASH_SOUND = 0x074Eu,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}
static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The byte at `at` plus a random number below it ($00F686), as a word. */
static uint16_t draw(uint32_t self, uint32_t at) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + at)) + sor2_r8(self + at));
}

/* Count +$D0 down: true when it went below zero. */
static bool counted_out(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    return (n & 0x8000u) != 0u;
}

/* Face as bit 0 of the target's bits (the target is not to the left). */
static void face_target(uint32_t self, uint8_t dirs) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 1u)));
}

static void stand(uint32_t self);

/* $01FACE: walk past for a while (move kind 8). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, 0x10u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $01FBC2: by the odds +$C4, face the target and take state $2E. */
static void far_attack(uint32_t self, const sor2_target_t *t) {
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xC4u)) {
        walk_past(self, t);
        return;
    }
    face_target(self, t->dirs);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x04u);
    sor2_w16(self + OBJ_STATE, 0x2Eu);
}

/* $01FA6E onward: not close enough to grab. */
static void approach(uint32_t self, const sor2_target_t *t) {
    if (t->dy > 7u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    /* $01FA74: the target faces away: by the odds +$FD, one within $46
     * across in animation $30 or above is charged (state $26) */
    if ((t->dirs & 4u) != 0u && (uint8_t)sor2_random() <= sor2_r8(self + 0xFDu) && t->dx <= 0x46u &&
        sor2_r16(t->target + OBJ_ANIM) >= 0x30u) {
        set8(self + OBJ_FLAGS_48, 0x01u);
        sor2_w16(self + OBJ_MOVE_D0, 0x0Fu);
        sor2_w32(self + OBJ_SPEED_X, 0u);
        set_anim(self, 0x20u);
        sor2_w16(self + OBJ_STATE, 0x26u);
        return;
    }
    /* $01FA9C */
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (sor2_r16(t->target + OBJ_50) != 0u || t->dx >= 0xC8u) {
        walk_past(self, t);
    } else if (t->dx < 0x44u) {
        /* $01FB02 */
        if (sor2_r16(t->target + OBJ_ANIM) >= 0x30u) {
            sor2_w16(self + OBJ_MOVE, 0x0Cu);
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xC2u));
        } else if (sor2_r16(t->target + OBJ_OFFSET_Y) != 0u) {
            sor2_w16(self + OBJ_MOVE, 0x0Bu);
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xC1u));
        } else {
            sor2_w16(self + OBJ_MOVE, 9u);
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFCu));
        }
    } else if (t->dx < 0x82u) {
        far_attack(self, t);
    } else if ((uint8_t)sor2_random() < sor2_r8(self + 0xC3u)) {
        /* $01FB96 */
        face_target(self, t->dirs);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w16(self + OBJ_STATE, 0x30u);
        set_anim(self, 0x1Au);
    } else {
        walk_past(self, t);
    }
}

/* $01FC3A: grab the target (state $0C or $0E for it), then $00552C. */
static void grab(uint32_t self, uint32_t target) {
    clr8(target + OBJ_FLAGS_49, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) set8(target + OBJ_FLAGS_49, 0x01u);
    set8(self + OBJ_FLAGS_49, 0x20u);
    set8(target + OBJ_FLAGS_49, 0x10u);
    sor2_w32(self + OBJ_HOLDING, target);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w32(target + OBJ_HELD_BY, self);
    sor2_w32(target + OBJ_HOLDING, 0u);
    if (((sor2_r16(target + OBJ_ANIM) ^ sor2_r16(self + OBJ_ANIM)) & 1u) != 0u) {
        set_anim(target, 0x0Cu);
        sor2_w16(target + OBJ_STATE, 0x0Cu);
    } else {
        set_anim(target, 0x0Eu);
        sor2_w16(target + OBJ_STATE, 0x0Eu);
    }
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + OBJ_HOLD_TIME));
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $01FA44: decide anew from where the strict target ($00F342) is. */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist < 0x20u) {
        /* $01FBFE: close to a target that can be hit, not held or
         * holding, on the ground and not busy: grab it by the odds +$FF,
         * else stand a moment */
        const uint8_t f = sor2_r8(t.target + OBJ_FLAGS_49);
        if ((f & 0x80u) == 0u || (f & 0x30u) != 0u || sor2_r16(t.target + OBJ_OFFSET_Y) != 0u ||
            sor2_r16(t.target + OBJ_50) != 0u) {
            approach(self, &t);
            return;
        }
        if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFFu)) {
            /* $01F88C */
            sor2_w16(self + OBJ_MOVE_D0, 2u);
            sor2_w16(self + OBJ_MOVE, 0u);
            stand(self);
            return;
        }
        grab(self, t.target);
        return;
    }
    if (t.dist > 0xB8u) {
        far_attack(self, &t);
        return;
    }
    approach(self, &t);
}

/* $01F8B2: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    if (counted_out(self)) decide(self);
}

/* $01F896: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $01F94A: one step of the walk ($00EFA0, animation $46). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, WALK_ANIM);
    count_down(self);
}

/* $01F924: while walking, a target that can be hit and is close (dX + dY
 * below $18), or level (dY at most 7) within $C8 across, makes it decide
 * anew. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u &&
        ((uint16_t)(t->dx + t->dy) < 0x18u || (t->dy <= 7u && t->dx < 0xC8u))) {
        decide(self);
        return;
    }
    walk(self);
}

/* $01F958, $01F996: count +$D0 down; below zero the next move kind, +$D0
 * drawn from the byte at `odds`, `state`, animation `anim` and `sound`. */
static void step_to(uint32_t self, uint32_t odds, uint16_t state, uint16_t anim, uint16_t sound) {
    if (!counted_out(self)) return;
    sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, odds));
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
    sor2_sound_request(sound);
}

/* $01F9E4, $01FA14: count +$D0 down; below zero move kind 0, `state`,
 * animation `anim` and `sound`. */
static void finish_to(uint32_t self, uint16_t state, uint16_t anim, uint16_t sound) {
    if (!counted_out(self)) return;
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
    sor2_sound_request(sound);
}

/* $01F822: the move kind +$CE's code (the word offsets at $01F830). */
static void by_move(uint32_t self, const sor2_target_t *t) {
    for (;;) {
        switch (sor2_r16(self + OBJ_MOVE)) {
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
            /* $01F84A: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u:
            step_to(self, 0xC0u, 0x16u, 0x30u, CHARGE_SOUND);
            return;
        case 0x0Au:
            step_to(self, 0xC1u, 0x18u, 0x32u, LEAP_SOUND);
            return;
        case 0x0Bu:
            if (t->dy > 7u || t->dx > 0x44u) {
                decide(self);
                return;
            }
            finish_to(self, 0x1Eu, 0x34u, LEAP_SOUND);
            return;
        case 0x0Cu:
            finish_to(self, 0x28u, 0x3Eu, DASH_SOUND);
            return;
        default:
            /* The original reads an offset past its thirteen-entry table. */
            sor2_outside_slice(0x01F82Eu);
            return;
        }
    }
}

/*
 * @routine $01F800
 *
 * State 2 of kind $32 (table $01F626), walking about: +$C8 = +$FE, then
 * the hit and held reactions ($00541A, $00552C; either taken ends the
 * frame). With a strict target ($00F342) it faces it every eighth frame
 * ($00F06A) and runs its move kind +$CE (the word offsets at $01F830): 0
 * stand, 1 walk and check, 2 to 4 a way to the target ($00F496, $00F5B2
 * with base +$D4, $00F520 with +$D4) then walk and check, 5 and 6 a way
 * from it or turned by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick
 * ($00F234) then kind 5's code, 8 walk, 9 and $0A count down to the next
 * kind (state $16, sound $074C; state $18, sound $074D), $0B (level and
 * within $44 across, else decide) and $0C count down to state $1E (sound
 * $074D) or $28 (sound $074E). Walking and standing count +$D0 down and
 * decide anew below zero ($01FA44: from the strict target's distances, a
 * grab (state $0C or $0E for the target, then $00552C) by the odds +$FF,
 * $00F0E0, a walk past (kind 8), a charge (state $26), states $2E and $30
 * by the odds +$C4 and +$C3, or kinds 9, $0B and $0C). Without a strict
 * target it goes for any ($00F234: faces it, +$D0 2, a way at distance
 * $80 by $00F5B2, then walk), or with none stands. The dispatcher reads no
 * register it leaves.
 */
void sor2_kind32_walk_state(uint32_t self) {
    sor2_w8(self + OBJ_C8, sor2_r8(self + OBJ_HOLD_TIME));
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        by_move(self, &t);
        return;
    }
    const sor2_target_t any = sor2_pick_target(self);
    if (!any.found) {
        stand(self);
        return;
    }
    sor2_face_target_every8(self, any.dirs);
    sor2_w16(self + OBJ_MOVE_D0, 2u);
    const sor2_stand_off_t so = sor2_enemy_stand_off(self, STAND_OFF);
    if (!so.found || (so.way & 0x8000u) != 0u) {
        stand(self);
        return;
    }
    sor2_w16(self + OBJ_MOVE_D2, so.way);
    sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
    walk(self);
}
