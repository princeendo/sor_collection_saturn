/*
 * Enemy kind $1E (M2.2c): its walking state, which the enemy dispatcher
 * ($00DD9E) reaches through the kind's state table at $01907E (a long a
 * state, slot state / 2 - 1).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* bit 0 */
    OBJ_X = 0x20u,         /* word: the shadow's X */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,  /* bit 0 */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: can be hit */
    OBJ_OFFSET_Y = 0x5Eu,  /* word: the height above the shadow */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    CAMERA_X = 0xFFFFFC22u, /* word */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    STAND_OFF = 0x70u,     /* $00F5B2's base without a strict target */
    CHARGE_SOUND = 0x074Cu,
    LEAP_SOUND = 0x074Du,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* The byte at `at` plus a random number below it ($00F686), as a word. */
static uint16_t draw(uint32_t self, uint32_t at) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + at)) + sor2_r8(self + at));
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
        sor2_enemy_move0(self);
    } else {
        sor2_enemy_move1(self);
    }
}

/* $01960E: leap at the target (state $20). */
static void leap(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, 0x20u);
    set_anim(self, 0x36u);
    sor2_sound_request(LEAP_SOUND);
}

/* $019638: by the odds +$FF, move kind 3 ($00F182) or state $22. */
static void close_in(uint32_t self) {
    if ((uint8_t)sor2_random() > sor2_r8(self + 0xFFu)) {
        sor2_enemy_move3(self);
        return;
    }
    sor2_w16(self + OBJ_STATE, 0x22u);
    set_anim(self, 0x38u);
}

/* $01952E: decide anew from where the strict target ($00F342) is. */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist > 0xB8u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dist < 0x10u) {
        close_in(self);
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx > 0x58u) {
        /* $019572: walk past for a while (move kind 8) */
        sor2_w16(self + OBJ_MOVE, 8u);
        const uint16_t d1 = t.dy > 1u ? t.dirs : sor2_r8(FRAME_COUNT);
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) << 1));
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
        sor2_w16(self + OBJ_MOVE_D6, 0x10u);
        return;
    }
    /* $0195A6: the target faces away: by the odds +$FE, a target in
     * animation $30 or above is charged (state $24) */
    if ((t.dirs & 4u) != 0u && (uint8_t)sor2_random() <= sor2_r8(self + 0xFEu) &&
        sor2_r16(t.target + OBJ_ANIM) >= 0x30u) {
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) | 0x01u));
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Au));
        sor2_w32(self + OBJ_SPEED_X, 0u);
        set_anim(self, 0x06u);
        sor2_w16(self + OBJ_STATE, 0x24u);
        return;
    }
    /* $0195C2 */
    if (sor2_r16(t.target + OBJ_OFFSET_Y) != 0u) {
        leap(self);
    } else if (t.dx > 0x4Eu) {
        close_in(self);
    } else if (t.dx > 0x34u) {
        sor2_w16(self + OBJ_MOVE, 0x0Bu);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu));
    } else {
        sor2_w16(self + OBJ_MOVE, 9u);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFCu));
    }
}

/* $0193C6: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $0193AA: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $019452: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $019438: while walking, a target that can be hit, level (dY at most 7)
 * and within $58 across makes it decide anew. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 7u && t->dx < 0x58u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $019460, $0194A0: count +$D0 down; below zero the next move kind, +$D0
 * drawn from the byte at `odds`, state $18 and sound $074C. */
static void charge_step(uint32_t self, uint32_t odds) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) == 0u) return;
    sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, odds));
    sor2_w16(self + OBJ_STATE, 0x18u);
    set_anim(self, 0x32u);
    sor2_sound_request(CHARGE_SOUND);
}

/* $0194FE: count +$D0 down; below zero leap (state $1E, sound $074D). */
static void leap_step(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) == 0u) return;
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    set_anim(self, 0x34u);
    sor2_sound_request(LEAP_SOUND);
}

/* $019326: the move kind +$CE's code (the word offsets at $019334). */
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
            /* $01934C: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u:
            charge_step(self, 0xFCu);
            return;
        case 0x0Au:
            if (t->dy > 7u || t->dx > 0x4Eu) {
                decide(self);
            } else if (t->dx <= 0x38u) {
                charge_step(self, 0xFDu);
            } else {
                leap_step(self);
            }
            return;
        case 0x0Bu:
            if (t->dy > 7u || t->dx > 0x4Eu) {
                decide(self);
            } else {
                leap_step(self);
            }
            return;
        default:
            /* The original reads an offset past its twelve-entry table. */
            sor2_outside_slice(0x019332u);
            return;
        }
    }
}

/*
 * @routine $01930A
 *
 * State 2 of kind $1E (table $01907E), walking about: the hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). With a
 * strict target ($00F342) it faces it every eighth frame ($00F06A) and
 * runs its move kind +$CE (the word offsets at $019334): 0 stand, 1 walk
 * and check, 2 to 4 a way to the target ($00F496, $00F5B2 with base +$D4,
 * $00F520 with +$D4) then walk and check, 5 and 6 a way from it or turned
 * by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234) then
 * kind 5's code, 8 walk, 9 and $0A count down to a charge (state $18,
 * sound $074C; $0A only level and within $38 across, from $38 to $4E it
 * counts toward the leap as $0B), $0B count down to a leap (state $1E,
 * sound $074D) while level and within $4E. Walking and standing count
 * +$D0 down and decide anew below zero ($01952E: from the strict target's
 * distances, a move kind from $00F0E0's tails or $00F0E0, a walk past
 * (kind 8), a charge at a low target (state $24), a leap at one in the
 * air (state $20, sound $074D), state $22, or kinds 9 and $0B). Without a
 * strict target it goes for any ($00F234: faces it, +$D0 2, a way at
 * distance $70 by $00F5B2, then walk), or with none walks about ($00F088)
 * unless its move kind is 0 (stand) or 1 (walk) and +$D0 is not 1. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind1e_walk_state(uint32_t self) {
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
        const sor2_stand_off_t so = sor2_enemy_stand_off(self, STAND_OFF);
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
