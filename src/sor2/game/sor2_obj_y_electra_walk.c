/*
 * Electra (enemy kind $10), M2.2b: state 2, walking about and deciding
 * what to do next, which the enemy dispatcher ($00DD9E) reaches through
 * the state table at $0158F8.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: can be hit */
    OBJ_HEIGHT = 0x5Eu,    /* word: the height above the shadow */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_LEVEL = 0xDFu,     /* byte */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    WALK_ANIM = 0x1Eu,
    WHIP_SOUND = 0x042Bu,
    JUMP_SOUND = 0x0208u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* The byte at `base` plus a random number below the byte at `range`
 * ($00F686), as a word (the original's ADD.B on a result below $100). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/* $00F1B4: the tail of $00F0E0 that gives move kind 4. */
static void move4(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 4u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xF7u, 0xF6u));
    sor2_w16(self + OBJ_MOVE_D4, sor2_random_below(2u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xF5u, 0xF4u));
}

/* $015C8E: walk past the target for a while (move kind 9). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 9u);
    sor2_w16(self + OBJ_MOVE_D6, 8u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x19u));
}

/* $015CEC: whip (move kind 8) after a short wait. */
static void whip_soon(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x0Au) + 4u));
}

/* $015D22: jump (state $1E, sound $0208). */
static void jump(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x34u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    sor2_sound_request(JUMP_SOUND);
}

/*
 * @inside $015DCC
 *
 * Take an effect slot ($00E356; with none free its A0 past the
 * last, which the original uses untested) for one link of the spark
 * chain: `prev`'s +$1F links it by its index ((slot - $FFFA00) >> 5),
 * kind $10, the tile base +$0A of `self`, state 2, at `self`'s shadow
 * position + ($4E, or -$4E facing left; -$2B), +$1F $FF, animation $1A. */
static uint32_t spark_link(uint32_t self, uint32_t prev) {
    const uint32_t obj = sor2_take_effect_slot().obj;
    sor2_w8(prev + 0x1Fu, (uint8_t)((uint16_t)(obj - 0xFFFFFA00u) >> 5));
    sor2_w16(obj + 0x0Cu, 0x10u);
    sor2_w16(obj + 0x0Au, sor2_r16(self + 0x0Au));
    sor2_w8(obj + 0x1Eu, 0u);
    sor2_w16(obj + OBJ_STATE, 2u);
    sor2_w16(obj + 0x10u, 0xFFFFu);
    sor2_w32(obj + 0x02u, sor2_r32(self + 0x20u));
    sor2_w32(obj + 0x06u, sor2_r32(self + 0x24u));
    sor2_w16(obj + 0x02u, (uint16_t)(sor2_r16(obj + 0x02u) + 0x4Eu));
    if ((sor2_r8(self + 0x0Fu) & 0x01u) == 0u) sor2_w16(obj + 0x02u, (uint16_t)(sor2_r16(obj + 0x02u) - 0x9Cu));
    sor2_w16(obj + 0x06u, (uint16_t)(sor2_r16(obj + 0x06u) - 0x2Bu));
    sor2_w8(obj + 0x1Fu, 0xFFu);
    sor2_w16(obj + OBJ_ANIM, 0x1Au);
    return obj;
}

/*
 * @inside $015D94
 *
 * A chain of nine effect objects from `self` (each linked from the one
 * before by +$1F): the first with animation $1C, the last $22 and its Y
 * +$06 one higher. The route without the held life runs it at tick 22080.
 */
static void spark_chain(uint32_t self) {
    uint32_t obj = spark_link(self, self);
    sor2_w16(obj + OBJ_ANIM, 0x1Cu);
    for (unsigned i = 0; i < 8u; i++) obj = spark_link(self, obj);
    sor2_w16(obj + OBJ_ANIM, 0x22u);
    sor2_w16(obj + 0x06u, (uint16_t)(sor2_r16(obj + 0x06u) - 1u));
}

/* $015D4C: off the screen move kind 4; else by the odds +$FD move kind 3,
 * or with fewer than 9 free effect slots ($00E390) whip soon, else the
 * spark chain ($015D94; state $1C). */
static void far_choice(uint32_t self) {
    if (sor2_off_screen_x(self)) {
        move4(self);
        return;
    }
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFDu)) {
        sor2_enemy_move3(self);
        return;
    }
    if (sor2_count_free_effects() < 9u) {
        whip_soon(self);
        return;
    }
    spark_chain(self);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    set_anim(self, 0x38u);
    sor2_w16(self + OBJ_STATE, 0x1Cu);
}

/* $015CC0: within $A0 across of a target that can be hit. */
static void near_target(uint32_t self, const sor2_target_t *t) {
    if (sor2_r8(self + OBJ_LEVEL) >= 4u) {
        if (sor2_r16(t->target + OBJ_ANIM) >= 0x30u) {
            jump(self);
            return;
        }
        if (sor2_r16(t->target + OBJ_HEIGHT) != 0u) {
            /* $015D02 */
            sor2_w16(self + OBJ_MOVE, 8u);
            sor2_w16(self + OBJ_MOVE_D0, t->dx > 0x1Cu ? (uint16_t)((uint16_t)(t->dx - 0x1Cu) >> 1) : 0u);
            return;
        }
        if (t->dx > 0x55u) {
            far_choice(self);
            return;
        }
    }
    /* $015CE0 */
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFCu)) {
        walk_past(self, t);
        return;
    }
    whip_soon(self);
}

/* $015C52: decide anew from where the strict target ($00F342) is. */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist > 0x98u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dist < 0x18u) {
        jump(self);
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        /* $015C88 */
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx < 0xA0u) {
        near_target(self, &t);
        return;
    }
    walk_past(self, &t);
}

/* $015BA2: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $015B96: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    count_down(self);
}

/* $015C16: one step of the walk ($00EFA0, animation $1E). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, WALK_ANIM);
    count_down(self);
}

/* $015BFC: a target that can be hit, level with her (|dY| at most 6) and
 * within $A0 across makes her decide anew; else walk. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 6u && t->dx < 0xA0u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $015B1C: the move kind +$CE's code (the word offsets at $015B2A). */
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
            /* $015BF2 ($00F496 always clears C) */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, t);
            return;
        case 3u: {
            /* $015BBC */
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
            /* $015BAC */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, t);
            return;
        case 5u:
            /* $015BD2 */
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            return;
        case 6u:
            /* $015BE4 */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            walk(self);
            return;
        case 7u:
            /* $015B3E: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u: {
            /* $015C20: count down, then whip (state $1A) */
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x1Au);
            set_anim(self, 0x36u);
            sor2_sound_request(WHIP_SOUND);
            return;
        }
        case 9u:
            walk(self);
            return;
        default:
            /* The original reads an offset past its ten-entry table. */
            sor2_outside_slice(0x015B28u);
            return;
        }
    }
}

/*
 * @routine $015B04
 *
 * State 2 of Electra (kind $10, table $0158F8), walking about: the hit and
 * held reactions first ($00541A, $00552C; either taken ends the frame).
 * With a target ($00F342, strict) she faces it every eighth frame
 * ($00F06A) and runs her move kind +$CE (ten word offsets at $015B2A): 0
 * stand, 1 walk and check, 2 to 4 a way to the target ($00F496, $00F5B2
 * with base +$D4, $00F520 with +$D4) then walk and check, 5 and 6 a way
 * from it or to it then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234)
 * then kind 5's code, 8 count down then whip (state $1A, sound $042B), 9
 * walk (animation $1E). Walking and standing count +$D0 down and decide
 * anew below zero ($015C52: from the strict target's distances a move
 * kind of $00F0E0 or its tails, a jump (state $1E, sound $0208), a whip,
 * a walk past, or the spark chain $015D94 (state $1C; on the route at tick
 * 35688, after Stage 1, and at 22080 on the route without the held life). Without a strict target she goes for any ($00F234: faces it, +$D0 2, a way at
 * distance $90 by $00F5B2, then walk); with none she stands or walks on
 * by her move kind 0 or 1 unless +$D0 is 1, else walks about ($00F088,
 * which no Stage 1 route runs). The dispatcher reads no register it
 * leaves.
 */
void sor2_electra_walk(uint32_t self) {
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
        const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x90u);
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
    sor2_outside_slice(0x00F088u);
}
