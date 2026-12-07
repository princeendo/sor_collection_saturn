/*
 * Enemy kind $1A (M2.2c): state 2 of its table at $0184D2, walking
 * about, which the enemy dispatcher ($00DD9E) reaches from Stage 2 on.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0 the facing */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,   /* the target's bit 7: can be hit */
    OBJ_OFFSET_Y = 0x5Eu,   /* the target's height above its shadow */
    OBJ_MOVE = 0xCEu,       /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,    /* word: the move's count */
    OBJ_MOVE_D2 = 0xD2u,    /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,    /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,    /* word: the walk speed */
    OBJ_LEVEL = 0xDFu,      /* byte */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    MOVES = 0x01877Cu,      /* word offsets by +$CE, from their own address */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* The byte at `base` plus a random number below the byte at `range` ($00F686). */
static uint16_t draw(uint32_t self, uint32_t range, uint32_t base) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + range)) + sor2_r8(self + base));
}

/* Count +$D0 down; true while it is not negative. */
static bool count_left(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    return (n & 0x8000u) == 0u;
}

/* $01897A: walk past the target for a while (move kind 8). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, 0x10u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $0189EE: within $6E across from level 6: a target standing low (its
 * animation below $30) from level 5 gives kind 4 or $0B by the odds +$FE;
 * otherwise kind 3 or state $1E by the odds +$FF. */
static void far_attack(uint32_t self, const sor2_target_t *t) {
    if (sor2_r16(t->target + OBJ_ANIM) < 0x30u && sor2_r8(self + OBJ_LEVEL) >= 5u) {
        if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFEu)) {
            sor2_enemy_move4(self);
            return;
        }
        sor2_w16(self + OBJ_MOVE, 0x0Bu);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));
        return;
    }
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFFu)) {
        sor2_enemy_move3(self);
        return;
    }
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    set_anim(self, 0x06u);
}

/* $01892C: decide anew from where the strict target ($00F342) is. */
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
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx < 0x38u) { /* $0189AE */
        if (sor2_r8(self + OBJ_LEVEL) >= 4u && sor2_r16(t.target + OBJ_OFFSET_Y) != 0u) {
            sor2_w16(self + OBJ_STATE, 0x1Cu);
            set_anim(self, 0x36u);
            return;
        }
        sor2_w16(self + OBJ_MOVE, 9u);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));
        return;
    }
    if (sor2_r8(self + OBJ_LEVEL) >= 6u && t.dx < 0x6Eu) {
        far_attack(self, &t);
        return;
    }
    walk_past(self, &t);
}

/* $01880E: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    if (!count_left(self)) decide(self);
}

/* $0187F2: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $01889A: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $018880: a target that can be hit, within 6 in depth and nearer than
 * $6E across, makes it decide anew; otherwise it walks. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 6u && t->dx < 0x6Eu) {
        decide(self);
        return;
    }
    walk(self);
}

/* $01876E: the move kind +$CE's code (the word offsets at $01877C). */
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
            /* $018794: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: /* $0188A8: when the count runs out, kind $0A and state $16 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x30u);
            return;
        case 0x0Au: /* $0188D8: out of reach decides; then state $18 */
            if (t->dy > 7u || t->dx > 0x44u) {
                decide(self);
                return;
            }
            if (count_left(self)) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x18u);
            set_anim(self, 0x32u);
            return;
        case 0x0Bu: /* $01890A: when the count runs out, state $1A */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x1Au);
            set_anim(self, 0x34u);
            return;
        default: { /* past the table: whatever its words point at */
            const uint32_t at = MOVES + (uint32_t)(int32_t)(int16_t)(uint16_t)(move * 2u);
            sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
            return;
        }
        }
    }
}

/*
 * @routine $018752
 *
 * State 2 of kind $1A (table $0184D2), walking about: the hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). With a
 * strict target ($00F342) it faces it every eighth frame ($00F06A) and
 * runs its move kind +$CE: 0 stand, 1 walk and check, 2 to 4 a way to
 * the target ($00F496, $00F5B2 with base +$D4, $00F520 with +$D4) then
 * walk and check, 5 and 6 a way from it or turned by +$D4 then walk, 7
 * kind 5 ($00F1E8) and a new pick ($00F234) then kind 5's code, 8 walk,
 * 9 to $0B count down to an attack (states $16, $18, $1A). Walking and
 * standing count +$D0 down and decide anew below zero ($01892C: from the
 * strict target's distances, a move kind from $00F0E0 or its tails, a
 * walk past (kind 8), a count to an attack, or states $1C and $1E).
 * Without a strict target it goes for any ($00F234: faces it, +$D0 2, a
 * way at distance $98 by $00F5B2 with speed +$D6 = $0C, then walk), or
 * with none walks about ($00F088) unless its move kind is 0 (stand) or 1
 * (walk) and +$D0 is not 1. The dispatcher reads no register it leaves.
 */
void sor2_kind1a_walk_state(uint32_t self) {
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
        const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x98u);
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
    sor2_enemy_wander(self);
}
