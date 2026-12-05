/*
 * An enemy walking toward or around its target (M2.2b): the enemy state
 * handler at $013DAA, the most frequent one on the route. Its move kind
 * +$CE (drawn by $00F0E0 and the kinds below) chooses how it goes.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,
    OBJ_KIND = 0x0Cu,      /* word: 8 is the first enemy set */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0 the facing */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: grabs from nearer */
    OBJ_FLAGS_49 = 0x49u,  /* the target's bit 7: in reach */
    OBJ_HEIGHT = 0x5Eu,    /* the target's height word */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_COUNT = 0xD0u,     /* word: the move's count */
    OBJ_WAY = 0xD2u,       /* word: the way it walks */
    OBJ_MOVE_D4 = 0xD4u,
    OBJ_SPEED = 0xD6u,
    OBJ_GRAB_ODDS = 0xDFu, /* byte */
    SUBSTATES = 0x013DFAu, /* word offsets by +$CE, from their own address */
};

/* A byte, the byte at `base` plus a random number below the byte at
 * `range` ($00F686), as a word (the original's ADD.B). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/* The animation keeps its facing bit and takes `anim`. */
static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | anim));
}

/* State `state`, its animation and the sound `sound`: an attack begins. */
static void attack(uint32_t self, uint16_t state, uint16_t anim, uint16_t sound) {
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
    sor2_sound_request(sound);
}

/*
 * $013FE2: decide anew from the strict target ($00F342). None: move kind
 * 0 ($00F11A). Farther than $C8: kind 6 ($00F212); than $B8: kind 4
 * ($00F1B4). More than 7 apart in depth, or the target out of reach (+$49
 * bit 7 clear): $00F0E0 draws. Within $48 across with +$32 bit 0: kind 7,
 * a grab ($01406E). Within $2C: kind 8 (or $0A, half as long, for an
 * enemy not of set 8 with +$DF of 5 or more and its target off the
 * ground); else $00F0E0 draws.
 */
static void decide(uint32_t self) {
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) { /* $00F11A */
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_COUNT, draw(self, 0xE7u, 0xE6u));
        return;
    }
    if (t.dist > 0xC8u) { /* $00F212 */
        sor2_w16(self + OBJ_MOVE, 6u);
        sor2_w16(self + OBJ_SPEED, 0x18u);
        sor2_w16(self + OBJ_COUNT, 0x1Eu);
        sor2_w16(self + OBJ_MOVE_D4, (uint16_t)(sor2_random_below(3u) - 1u));
        return;
    }
    if (t.dist > 0xB8u) { /* $00F1B4 */
        sor2_w16(self + OBJ_MOVE, 4u);
        sor2_w16(self + OBJ_SPEED, draw(self, 0xF7u, 0xF6u));
        sor2_w16(self + OBJ_MOVE_D4, sor2_random_below(2u));
        sor2_w16(self + OBJ_COUNT, draw(self, 0xF5u, 0xF4u));
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_32) & 1u) != 0u && t.dx <= 0x48u) { /* $01406E */
        sor2_w16(self + OBJ_MOVE, 7u);
        sor2_w16(self + OBJ_COUNT, 0u);
        attack(self, 0x1Eu, 0x3Eu, 0x0423u);
        return;
    }
    if (t.dx > 0x2Cu) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (sor2_r16(self + OBJ_KIND) == 8u || sor2_r8(self + OBJ_GRAB_ODDS) < 5u ||
        sor2_r16(t.target + OBJ_HEIGHT) == 0u) {
        sor2_w16(self + OBJ_MOVE, 8u);
        sor2_w16(self + OBJ_COUNT, draw(self, 0xFDu, 0xFCu));
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0x0Au);
    sor2_w16(self + OBJ_COUNT, (uint16_t)(draw(self, 0xFDu, 0xFCu) >> 1));
}

/* $013E66: the count +$D0 runs down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t c = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, c);
    if ((c & 0x8000u) != 0u) decide(self);
}

/* $013E5A: stand (the animation keeps only its facing bit), count down. */
static void stand(uint32_t self) {
    set_anim(self, 0u);
    count_down(self);
}

/* $013EEE: a step ($00EFA0, animation 2), count down. */
static void step(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 2u);
    count_down(self);
}

/* $013EC4: with the target in reach (+$49 bit 7) and within 7 in depth,
 * near enough across ($48 with +$32 bit 0, else $2C) decides anew;
 * otherwise a step. */
static void step_or_decide(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 7u) {
        if (((sor2_r8(self + OBJ_FLAGS_32) & 1u) != 0u && t->dx <= 0x48u) || t->dx <= 0x2Cu) {
            decide(self);
            return;
        }
    }
    step(self);
}

/* $013F48 and $013FA8 when the count has run out: kind 8's second blow
 * ($013F48) or the last ($013FA8). */
static bool count_left(uint32_t self) {
    const uint16_t c = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, c);
    return (c & 0x8000u) == 0u;
}

/*
 * $013DEC: the move kind +$CE's code, by the word offsets at $013DFA.
 * `t` is the target ($00F342, or $00F234 after kind 7 and near).
 */
static void run_move(uint32_t self, sor2_target_t t) {
    for (;;) {
        const uint16_t move = sor2_r16(self + OBJ_MOVE);
        switch (move) {
        case 0u: stand(self); return;
        case 1u: step_or_decide(self, &t); return;
        case 2u: /* $013EBA */
            sor2_w16(self + OBJ_WAY, sor2_enemy_way8(self));
            step_or_decide(self, &t);
            return;
        case 3u: { /* $013E80 */
            const sor2_stand_off_t s = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!s.found || (s.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_WAY, s.way);
            step_or_decide(self, &t);
            return;
        }
        case 4u: /* $013E70 */
            sor2_w16(self + OBJ_WAY, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            step_or_decide(self, &t);
            return;
        case 5u: /* $013E96: away */
            sor2_w16(self + OBJ_WAY, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            step(self);
            return;
        case 6u: /* $013EA8 */
            sor2_w16(self + OBJ_WAY, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            step(self);
            return;
        case 7u: /* $013DE4: kind 5 ($00F1E8), a new target, and run it */
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u: /* $013EFA: the first blow when the count runs out */
            if (t.dy > 7u || t.dx > 0x2Cu) {
                decide(self);
                return;
            }
            if (count_left(self)) return;
            sor2_w16(self + OBJ_MOVE, 9u);
            sor2_w16(self + OBJ_COUNT, draw(self, 0xFDu, 0xFCu));
            attack(self, 0x18u, 0x3Au, 0x074Cu);
            return;
        case 9u: /* $013F48: the second */
            if (t.dy > 7u || t.dx > 0x2Cu) {
                decide(self);
                return;
            }
            if (count_left(self)) return;
            attack(self, 0x18u, 0x3Au, 0x074Cu);
            if (sor2_r16(self + OBJ_KIND) == 8u) {
                sor2_w16(self + OBJ_MOVE, 7u);
                sor2_w16(self + OBJ_COUNT, 0u);
                return;
            }
            sor2_w16(self + OBJ_MOVE, 0x0Au);
            sor2_w16(self + OBJ_COUNT, draw(self, 0xFDu, 0xFCu));
            return;
        case 0x0Au: /* $013FA8: the last */
            if (t.dy > 7u) {
                decide(self);
                return;
            }
            if (count_left(self)) return;
            sor2_w16(self + OBJ_MOVE, 7u);
            sor2_w16(self + OBJ_COUNT, 0u);
            attack(self, 0x1Au, 0x3Cu, 0x074Du);
            return;
        default: { /* past the table: whatever its words point at */
            const uint32_t at = SUBSTATES + (uint32_t)(int32_t)(int16_t)(uint16_t)(move * 2u);
            sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
            return;
        }
        }
    }
}

/*
 * @routine $013DAA
 *
 * An enemy `self` (A2) walking toward or around its target. Set 8 with
 * +$32 bit 0 becomes state $22 and goes on into $0141E2 with the
 * dispatcher's D3.B (`d3`, which $0141E2 passes to $004FB2).
 * A hit ($00541A) or hold ($00552C) taken ends it. With a strict target
 * ($00F342) it faces it ($00F06A) and, nearer than $18, takes move kind 5
 * ($00F1E8) and a target again ($00F234); then runs its move kind +$CE
 * (run_move). With none, the loose target ($00F234): it faces it, +$D0 =
 * 2, and stands off at $60 ($00F5B2) as +$D2 with speed +$D6 = $0C, or
 * stands. With no player at all: move kind 0 stands, 1 steps, others and
 * a count of 1 go to $00F088 (outside the slice). Its callers ($00DD76's
 * and $010AF0's tables) read no register it leaves.
 */
void sor2_enemy_approach(uint32_t self, uint8_t d3) {
    if (sor2_r16(self + OBJ_KIND) == 8u && (sor2_r8(self + OBJ_FLAGS_32) & 1u) != 0u) {
        sor2_w16(self + OBJ_STATE, 0x22u);
        sor2_kind8_wield_state(self, d3);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        if (t.dist < 0x18u) {
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
        }
        run_move(self, t);
        return;
    }
    t = sor2_pick_target(self); /* $013E10 */
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        sor2_w16(self + OBJ_COUNT, 2u);
        const sor2_stand_off_t s = sor2_enemy_stand_off(self, 0x60u);
        if (!s.found || (s.way & 0x8000u) != 0u) {
            stand(self);
            return;
        }
        sor2_w16(self + OBJ_WAY, s.way);
        sor2_w16(self + OBJ_SPEED, 0x0Cu);
        step(self);
        return;
    }
    /* $013E3E */
    const uint16_t move = sor2_r16(self + OBJ_MOVE);
    if (sor2_r16(self + OBJ_COUNT) != 1u && move == 0u) {
        stand(self);
    } else if (sor2_r16(self + OBJ_COUNT) != 1u && move == 1u) {
        step(self);
    } else {
        sor2_outside_slice(0x00F088u);
    }
}
