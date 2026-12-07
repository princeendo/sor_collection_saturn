/*
 * Enemy kind $14 walking about (table $01C110, M2.2c, Stage 2 on): its
 * moves toward the players, the attacks it counts down to, and its grab.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0 the facing */
    OBJ_FACING = 0x0Fu,     /* byte: bit 0 */
    OBJ_FLAGS_32 = 0x32u,   /* bit 0: carries an item */
    OBJ_FLAGS_49 = 0x49u,   /* bit 0 the side; 4 held; 5 holding; 7 can be hit */
    OBJ_HEIGHT_HI = 0x5Eu,  /* word: the height's whole part */
    OBJ_HELD = 0x86u,       /* long: the object held */
    OBJ_HOLDER = 0x8Au,     /* long: the object holding it */
    OBJ_KIND = 0x0Cu,       /* word */
    OBJ_MOVE = 0xCEu,       /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,    /* word: the move's count */
    OBJ_MOVE_D2 = 0xD2u,    /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,    /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,    /* word: the walk speed */
    OBJ_FLAGS_DE = 0xDEu,   /* bit 0 */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    MOVES = 0x01C5FAu,      /* word offsets by +$CE, from their own address */
    RIDE_KIND = 0x003Eu,
    SOUND_SWING = 0x074Cu,
    SOUND_LUNGE = 0x0423u,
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

/* $00F162, a tail of $00F0E0: move kind 2. */
static void move2(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 2u);
    sor2_w16(self + OBJ_MOVE_D6, draw(self, 0xEEu, 0xEDu));
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + 0xECu));
}

/* $01C8DE: walk past the target for a while (move kind 8). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, 0x10u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $01C966: a target within $1A: unless it cannot be hit, is held or
 * holding, or is off the ground (move kind 5), and by the odds +$FE (else
 * $00F0E0), grab it: its side bit (+$49 bit 0) from self's facing, self
 * holding (bit 5) and it held (bit 4), linked both ways (+$86, +$8A), it
 * in state $0E with animation $0E and self's facing, +$D0 = $3C, +$CE 0,
 * and self's held reaction ($00552C). */
static void near(uint32_t self, const sor2_target_t *t) {
    const uint32_t target = t->target;
    const uint8_t f = sor2_r8(target + OBJ_FLAGS_49);
    if ((f & 0x80u) == 0u || (f & 0x10u) != 0u || (f & 0x20u) != 0u || sor2_r16(target + OBJ_HEIGHT_HI) != 0u) {
        sor2_enemy_move5(self);
        return;
    }
    if ((uint8_t)sor2_random() >= sor2_r8(self + 0xFEu)) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    uint8_t g = (uint8_t)(sor2_r8(target + OBJ_FLAGS_49) & ~0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) g |= 0x01u;
    sor2_w8(target + OBJ_FLAGS_49, g);
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x20u));
    sor2_w8(target + OBJ_FLAGS_49, (uint8_t)(sor2_r8(target + OBJ_FLAGS_49) | 0x10u));
    sor2_w32(self + OBJ_HELD, target);
    sor2_w32(self + OBJ_HOLDER, 0u);
    sor2_w32(target + OBJ_HOLDER, self);
    sor2_w32(target + OBJ_HELD, 0u);
    set_anim(target, 0x0Eu);
    sor2_w16(target + OBJ_STATE, 0x0Eu);
    sor2_w16(target + OBJ_ANIM,
             (uint16_t)((sor2_r16(target + OBJ_ANIM) & 0xFFFEu) | (sor2_r16(self + OBJ_ANIM) & 0x0001u)));
    sor2_w16(self + OBJ_MOVE_D0, 0x003Cu);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $01C836: decide anew: without an item, ride an item of kind $3E in
 * reach ($00F736, $00F7AC: state $46); else from where the strict target
 * ($00F342) is, a move kind ($00F0E0 or its tails), the grab, a walk past
 * (kind 8) or a count to an attack (kinds 9, $0B, $0C). */
static void decide(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) == 0u) {
        const sor2_slot_t ride = sor2_find_ride(self);
        if (ride.found && sor2_r16(ride.obj + OBJ_KIND) == RIDE_KIND) {
            sor2_enemy_pick_up_item(self, ride.obj);
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x46u);
            set_anim(self, 0x20u);
            return;
        }
    }
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if ((sor2_r8(t.target + OBJ_FLAGS_49) & 0x10u) != 0u) {
        move2(self);
        return;
    }
    if (t.dist > 0xB8u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dist < 0x1Au) {
        near(self, &t);
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u) {
        if (t.dx < 0x4Bu) {
            sor2_w16(self + OBJ_MOVE, 0x0Cu);
            sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFDu));
            return;
        }
    } else if (t.dx < 0x2Cu) {
        sor2_w16(self + OBJ_MOVE, 9u);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFCu, 0xFCu));
        return;
    } else if (t.dx < 0x38u) {
        sor2_w16(self + OBJ_MOVE, 0x0Bu);
        sor2_w16(self + OBJ_MOVE_D0, draw(self, 0xFDu, 0xFDu));
        return;
    }
    walk_past(self, &t);
}

/* $01C67E: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    if (!count_left(self)) decide(self);
}

/* $01C672: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    count_down(self);
}

/* $01C718: one step of the walk ($00EFA0, animation 2). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 2u);
    count_down(self);
}

/* $01C6F0: a held target gives move kind 2; one that can be hit, within
 * 7 in depth and nearer than $38 across, makes it decide anew; otherwise
 * it walks. */
static void check(uint32_t self, const sor2_target_t *t) {
    const uint8_t f = sor2_r8(t->target + OBJ_FLAGS_49);
    if ((f & 0x10u) != 0u) {
        move2(self);
        return;
    }
    if ((f & 0x80u) != 0u && t->dy <= 7u && t->dx < 0x38u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $01C766, $01C7B4, $01C7F4: out of reach (7 in depth, `reach` across)
 * decides anew; when the count runs out, true. */
static bool attack_due(uint32_t self, const sor2_target_t *t, uint16_t reach) {
    if (t->dy > 7u || t->dx > reach) {
        decide(self);
        return false;
    }
    return !count_left(self);
}

/* The swing (state $16, animation $38, sound $074C) with the count from
 * `range` and `base`, and the next move kind. */
static void swing(uint32_t self, uint32_t range_base) {
    sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
    sor2_w16(self + OBJ_MOVE_D0, draw(self, range_base, range_base));
    sor2_w16(self + OBJ_STATE, 0x16u);
    set_anim(self, 0x38u);
    sor2_sound_request(SOUND_SWING);
}

/* An attack's start: move kind and count cleared, `state` and `anim`,
 * and `sound`. */
static void attack(uint32_t self, uint16_t state, uint16_t anim, uint16_t sound) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
    sor2_sound_request(sound);
}

/* $01C5EC: the move kind +$CE's code (the word offsets at $01C5FA). */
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
            /* $01C614: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: /* $01C726: when the count runs out, the swing */
            if (count_left(self)) return;
            swing(self, 0xFCu);
            return;
        case 0x0Au: /* $01C766 */
            if (!attack_due(self, t, 0x2Cu)) return;
            swing(self, 0xFDu);
            return;
        case 0x0Bu: /* $01C7B4 */
            if (!attack_due(self, t, 0x38u)) return;
            attack(self, 0x30u, 0x3Au, SOUND_SWING);
            return;
        case 0x0Cu: /* $01C7F4 */
            if (!attack_due(self, t, 0x4Bu)) return;
            attack(self, 0x32u, 0x3Cu, SOUND_LUNGE);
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
 * @routine $01C5CA
 *
 * State 2 of kind $14 (table $01C110), walking about: +$DE bit 0
 * cleared, then the hit and held reactions ($00541A, $00552C; either
 * taken ends the frame). With a strict target ($00F342) it faces it every
 * eighth frame ($00F06A) and runs its move kind +$CE: 0 stand, 1 walk and
 * check, 2 to 4 a way to the target ($00F496, $00F5B2 with base +$D4,
 * $00F520 with +$D4) then walk and check, 5 and 6 a way from it or turned
 * by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234) then
 * kind 5's code, 8 walk, 9 to $0C count down to an attack (states $16,
 * $30, $32). Walking and standing count +$D0 down and decide anew below
 * zero ($01C836). Without a strict target it goes for any ($00F234:
 * faces it, +$D0 2, a way at distance $50 by $00F5B2 with speed +$D6 =
 * $0C, then walk), or with none walks about ($00F088) unless its move
 * kind is 0 (stand) or 1 (walk) and +$D0 is not 1. The dispatcher reads
 * no register it leaves.
 */
void sor2_kind14_walk_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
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
        const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x50u);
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
