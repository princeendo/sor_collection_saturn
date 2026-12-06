/*
 * Enemy kind $0C (M2.2b): state 2, walking about and deciding what to do
 * next, which the enemy dispatcher ($00DD9E) reaches through the state
 * table at $014426.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FLAGS_32 = 0x32u,  /* bit 0: holds an item */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_LIFTING = 0xC0u,   /* byte */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    RIDE_KIND = 0x3Cu,
    LAUGH_SOUND = 0x0213u,
    JUMP_SOUND = 0x074Cu,
    LEAP_SOUND = 0x074Du,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static bool holds_item(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u; }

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

/* $0148D6 and $014A0C: on an object of kind $3C it can ride ($00F736),
 * get on ($00F7AC, which no Stage 1 route runs). */
static bool ride(uint32_t self) {
    const sor2_slot_t r = sor2_find_ride(self);
    if (!r.found || sor2_r16(r.obj + OBJ_KIND) != RIDE_KIND) return false;
    sor2_outside_slice(0x00F7ACu);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w8(self + OBJ_LIFTING, 0u);
    sor2_w16(self + OBJ_STATE, 0x22u);
    set_anim(self, 0x0Au);
    return true;
}

/* $0149C8: move kind $0B, +$D0 drawn from +$FE and +$FF. */
static void move_b(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0x0Bu);
    sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFFu, 0xFEu));
    set_anim(self, 0x00u);
}

/* $014950: odds from $00F0E0; with none, holding an item move kind $0B,
 * else move kind 4. */
static void choose(uint32_t self) {
    if (!sor2_enemy_choose_move(self)) return;
    if (!holds_item(self)) {
        move4(self);
        return;
    }
    move_b(self);
}

/* $01493A: not level with the target. Not holding an item and $50 or
 * more across: ride ($0149FC), or take a free item object ($010F6C) and
 * go for an item (move kind $0E); else $014950. */
static void far_off(uint32_t self, const sor2_target_t *t) {
    if (!holds_item(self) && t->dx >= 0x50u) {
        if (ride(self)) return;
        if (sor2_take_item_slot().found) {
            sor2_w16(self + OBJ_MOVE, 0x0Eu);
            return;
        }
    }
    choose(self);
}

/* $0148BE: decide anew. */
static void decide(uint32_t self) {
    if (!holds_item(self) && ride(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist > 0xB8u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dist < 0x18u) {
        /* $0149BC */
        sor2_w16(self + OBJ_MOVE, 0x0Au);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        return;
    }
    if (t.dy <= 7u) {
        if (holds_item(self)) {
            if (t.dx < 0x78u) {
                move_b(self);
            } else if (sor2_off_screen_x(self)) {
                /* $0149EC */
                move_b(self);
            } else {
                sor2_w16(self + OBJ_MOVE, 0x0Cu);
            }
            return;
        }
        if (t.dx <= 0x32u) {
            /* $014998 */
            sor2_w16(self + OBJ_MOVE, 8u);
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));
            set_anim(self, 0x00u);
            return;
        }
        /* $014966: walk past the target for a while */
        sor2_w16(self + OBJ_MOVE, 0x0Du);
        sor2_w16(self + OBJ_MOVE_D6, 0x10u);
        const uint16_t d1 = t.dy > 1u ? t.dirs : sor2_r8(FRAME_COUNT);
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x0Au) + 0x14u));
        return;
    }
    far_off(self, &t);
}

/* $014764: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $014748: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $0147D4: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $0147C4: level with the target (|dY| at most 7) and within $82 across,
 * decide anew; else walk. */
static void check(uint32_t self, const sor2_target_t *t) {
    if (t->dy <= 7u && t->dx < 0x82u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $0146F2: no target to go for: laugh (animation $38), the sound $0213 at
 * its start and on its frame 1 of sequence 1. */
static void laugh(uint32_t self) {
    if ((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) == 0x38u) {
        if (sor2_r16(self + OBJ_FRAME) != 1u || sor2_r16(self + OBJ_ANIM_16) != 1u) return;
    } else {
        set_anim(self, 0x38u);
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0x14u);
    }
    sor2_sound_request(LAUGH_SOUND);
}

/* Count +$D0 down; below zero, true. */
static bool counted_out(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    return (n & 0x8000u) != 0u;
}

/* $01467E: the move kind +$CE's code (the word offsets at $01468C). */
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
            /* $0147B8 ($00F496 always clears C) */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, t);
            return;
        case 3u: {
            /* $01477E */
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
            /* $01476E */
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, t);
            return;
        case 5u:
            /* $014794 */
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            return;
        case 6u:
            /* $0147A6 */
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self);
            return;
        case 7u:
            /* $01473C: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
        case 9u:
            /* $0147DE: jump (state $16) */
            if (!counted_out(self)) return;
            sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFCu));
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x3Au);
            sor2_sound_request(JUMP_SOUND);
            return;
        case 0x0Au:
            /* $01481C: leap (state $18) */
            if (!counted_out(self)) return;
            sor2_w16(self + OBJ_MOVE, 7u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x18u);
            set_anim(self, 0x3Cu);
            sor2_sound_request(LEAP_SOUND);
            return;
        case 0x0Bu:
            /* $01484E: holding an item, throw it (state $1C) */
            if (!holds_item(self)) {
                far_off(self, t);
                return;
            }
            if (!counted_out(self)) return;
            sor2_w16(self + OBJ_MOVE, 7u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x1Cu);
            set_anim(self, 0x3Eu);
            return;
        case 0x0Cu:
            /* $01487C (state $1E) */
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 7u);
            sor2_w16(self + OBJ_STATE, 0x1Eu);
            set_anim(self, 0x40u);
            return;
        case 0x0Du:
            walk(self);
            return;
        case 0x0Eu:
            /* $01489A: lift an item (state $1A) */
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D2, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w8(self + OBJ_LIFTING, 0u);
            sor2_w16(self + OBJ_STATE, 0x1Au);
            set_anim(self, 0x08u);
            return;
        default:
            /* The original reads an offset past its fifteen-entry table. */
            sor2_outside_slice(0x01468Au);
            return;
        }
    }
}

/*
 * @routine $014664
 *
 * State 2 of kind $0C (table $014426), walking about: the hit and held
 * reactions first ($00541A, $00552C; either taken ends the frame). With a
 * target ($00F342, strict) it faces it every eighth frame ($00F06A) and
 * runs its move kind +$CE (fifteen word offsets at $01468C): 0 stand, 1
 * walk and check, 2 to 4 a way to the target ($00F496, $00F5B2 with base
 * +$D4, $00F520 with +$D4) then walk and check, 5 and 6 a way from it or
 * turned by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234)
 * then kind 5's code, 8 and 9 count down then jump (state $16, sound
 * $074C), $0A count down then leap (state $18, sound $074D), $0B holding
 * an item count down then throw (state $1C), else as $01493A, $0C state
 * $1E, $0D walk, $0E lift an item (state $1A). Walking and standing count
 * +$D0 down and decide anew below zero ($0148BE: ride an object of kind
 * $3C, which needs $00F7AC that no Stage 1 route runs; else from the
 * strict target's distances a move kind of $00F0E0 or its tails, or one
 * of its own). Without a strict target it goes for any ($00F234: faces
 * it, +$D0 2, a way at distance $70 by $00F5B2, then walk) unless that
 * one is in state 8 or $0A; with none it laughs (animation $38, sound
 * $0213). The dispatcher reads no register it leaves.
 */
void sor2_kind12_walk_state(uint32_t self) {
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
        laugh(self);
        return;
    }
    const uint16_t target_state = sor2_r16(any.target + OBJ_STATE);
    if (target_state == 8u || target_state == 0x0Au) {
        laugh(self);
        return;
    }
    sor2_face_target_every8(self, any.dirs);
    sor2_w16(self + OBJ_MOVE_D0, 2u);
    const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x70u);
    if (!so.found || (so.way & 0x8000u) != 0u) {
        stand(self);
        return;
    }
    sor2_w16(self + OBJ_MOVE_D2, so.way);
    sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
    walk(self);
}
