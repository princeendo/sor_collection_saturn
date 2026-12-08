/*
 * Enemy kind $24 (state table $011DB0, Stage 5 on, M2.2c): state 2,
 * walking about, deciding its moves and grabbing a player.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,     /* byte; bit 0 */
    OBJ_SPEED_X = 0x40u,    /* long */
    OBJ_SPEED_Y = 0x44u,    /* long */
    OBJ_HIT = 0x49u,        /* byte; bit 0 side, 4 held, 5 holding, 7 can be hit */
    OBJ_COUNT_50 = 0x50u,   /* word: the target's */
    OBJ_HEIGHT = 0x5Eu,     /* word: the target's height */
    OBJ_HELD = 0x86u,       /* long: the object it holds */
    OBJ_HOLDER = 0x8Au,     /* long: the object holding it */
    OBJ_LANDED = 0xC2u,     /* byte */
    OBJ_LEAP = 0xC5u,       /* byte: the leap at a target in the air drawn */
    OBJ_MOVE = 0xCEu,       /* word: the move kind */
    OBJ_COUNT = 0xD0u,      /* word: the move's frames left */
    OBJ_WAY = 0xD2u,        /* word: the way it walks */
    OBJ_MOVE_D4 = 0xD4u,    /* word: the move's parameter */
    OBJ_SPEED = 0xD6u,      /* word: the walk's speed */
    OBJ_COUNT_BASE = 0xFCu, /* byte */
    OBJ_COUNT_RANGE = 0xFDu, /* byte */
    OBJ_FAR_CHANCE = 0xFEu, /* byte */
    OBJ_LEAP_CHANCE = 0xFFu, /* byte */
    PAD_BITS = 0xFFFFFC11u, /* byte */
    MOVES = 0x012076u,      /* word offsets by +$CE, from their own address */
    SOUND_SWING = 0x074Cu,
    SOUND_LEAP = 0x074Du,
};

static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | anim));
}

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The original's SUBQ #1,+$D0 and BPL: true while the count is not negative. */
static bool count_left(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_COUNT) - 1u);
    sor2_w16(self + OBJ_COUNT, n);
    return (n & 0x8000u) == 0u;
}

/* $012200: +$C2, the move kind and its count cleared. */
static void end_move(uint32_t self) {
    sor2_w8(self + OBJ_LANDED, 0u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
}

/* $0121C2: the leap, state $24 (animation $3A, sound $074D). */
static void leap(uint32_t self) {
    sor2_w16(self + OBJ_STATE, 0x24u);
    set_anim(self, 0x3Au);
    sor2_sound_request(SOUND_LEAP);
    end_move(self);
}

/* $0122E4, $0122EA: move kind `move` with the count +$FC plus a random
 * number below +$FD ($00F686; a byte). */
static void count_to(uint32_t self, uint16_t move) {
    sor2_w16(self + OBJ_MOVE, move);
    const uint16_t r = sor2_random_below8(sor2_r8(self + OBJ_COUNT_RANGE));
    sor2_w16(self + OBJ_COUNT, (uint8_t)(r + sor2_r8(self + OBJ_COUNT_BASE)));
}

/* $012268: walk past (kind 8 at speed $10) one way or the other (bit 1
 * of the bits, or of $FFFC11 when within 1 in depth) for $0F-$22 frames. */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_SPEED, 0x10u);
    const uint8_t bits = t->dy <= 1u ? sor2_r8(PAD_BITS) : t->dirs;
    sor2_w16(self + OBJ_WAY, (uint16_t)((bits & 2u) * 2u));
    sor2_w16(self + OBJ_COUNT, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $0122FC: grab the target `obj` (it holds it: state $0C on the target,
 * facing it), count $10, then the hold reaction ($00552C). */
static void grab(uint32_t self, uint32_t obj) {
    clr8(obj + OBJ_HIT, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) or8(obj + OBJ_HIT, 0x01u);
    or8(self + OBJ_HIT, 0x20u);
    or8(obj + OBJ_HIT, 0x10u);
    sor2_w32(self + OBJ_HELD, obj);
    sor2_w32(self + OBJ_HOLDER, 0u);
    sor2_w32(obj + OBJ_HOLDER, self);
    sor2_w32(obj + OBJ_HELD, 0u);
    set_anim(obj, 0x0Cu);
    sor2_w16(obj + OBJ_STATE, 0x0Cu);
    const uint16_t face = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 0xFFFEu) | face));
    sor2_w16(self + OBJ_COUNT, 0x10u);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $012234: by the distance across: under $1E kind $0B, under $41 kind 9,
 * else kind $0C, each counting to its attack. */
static void close_attack(uint32_t self, uint16_t dx) {
    count_to(self, dx < 0x1Eu ? 0x0Bu : dx < 0x41u ? 9u : 0x0Cu);
}

/* $01220E: decide anew from where the strict target ($00F342) is. */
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
    if (t.dy > 7u) { /* $012248 */
        if (t.dist < 0x6Eu && (uint8_t)sor2_random_below(0x64u) < sor2_r8(self + OBJ_FAR_CHANCE)) {
            count_to(self, 0x0Au);
            return;
        }
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx >= 0x5Fu) {
        walk_past(self, &t);
        return;
    }
    if (t.dx < 0x28u) { /* $0122B2 */
        const uint32_t obj = t.target;
        const uint8_t hit = sor2_r8(obj + OBJ_HIT);
        if ((hit & 0x30u) == 0u && sor2_r16(obj + OBJ_HEIGHT) == 0u && (hit & 0x80u) != 0u &&
            sor2_r16(obj + OBJ_COUNT_50) == 0u) {
            grab(self, obj);
            return;
        }
    }
    close_attack(self, t.dx);
}

/* $0120E4: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    if (!count_left(self)) decide(self);
}

/* $0120C8: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    count_down(self);
}

/* $012166: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $01214C: a target that can be hit, within 6 in depth and nearer than
 * $A0 across, makes it decide anew; otherwise it walks. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_HIT) & 0x80u) != 0u && t->dy <= 6u && t->dx < 0xA0u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $012068: the move kind +$CE's code (the word offsets at $012076).
 * @inside $012118 (move kind 5, the sixth slot of the table at $012076:
 * a way from the target, then walk; 01201A.c's +$CE sweeps run it)
 * ($00F496 always clears C: its BCS branches are never taken.) */
static void by_move(uint32_t self, sor2_target_t t) {
    for (;;) {
        const uint16_t move = sor2_r16(self + OBJ_MOVE);
        switch (move) {
        case 0u:
            stand(self);
            return;
        case 1u:
            check(self, &t);
            return;
        case 2u:
            sor2_w16(self + OBJ_WAY, sor2_enemy_way8(self));
            check(self, &t);
            return;
        case 3u: {
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_WAY, so.way);
            check(self, &t);
            return;
        }
        case 4u:
            sor2_w16(self + OBJ_WAY, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, &t);
            return;
        case 5u:
            sor2_w16(self + OBJ_WAY, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self);
            return;
        case 6u:
            sor2_w16(self + OBJ_WAY, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self);
            return;
        case 7u: /* $012090: move kind 5, a new pick, and its code */
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: /* $012172 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x32u);
            sor2_sound_request(SOUND_SWING);
            end_move(self);
            return;
        case 0x0Au: /* $01219E */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x22u);
            set_anim(self, 0x06u);
            end_move(self);
            return;
        case 0x0Bu: /* $0121BC */
            if (count_left(self)) return;
            leap(self);
            return;
        case 0x0Cu: /* $0121E6 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x20u);
            set_anim(self, 0x36u);
            end_move(self);
            return;
        default: {
            const uint32_t at = MOVES + (uint32_t)(uint16_t)(move * 2u);
            sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
            return;
        }
        }
    }
}

/*
 * @routine $01201A
 *
 * Kind $24's state 2 for `self` (A2), walking about: the hit and hold
 * reactions ($00541A, $00552C; taken: nothing more). With a strict
 * target ($00F342) it faces it every eighth frame ($00F06A). A target
 * on the floor clears +$C5; one off it (jumping), while +$C5 is 0,
 * nearer than $50 across and $0C in depth, sets +$C5 and, with a random
 * number below $64 ($00F6A0) under +$FF, it leaps at it (+$C5 0, state
 * $24, sound $074D). Else it
 * runs its move kind +$CE: 0 stand, 1 walk and check (decide anew near a
 * target), 2 to 4 a way to the target ($00F496, $00F5B2 with +$D4,
 * $00F520 with +$D4) then walk and check, 5 and 6 a way from it or
 * turned by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234),
 * 8 walk, 9 to $0C count down to an attack (states $16 with sound $074C,
 * $22, $24 with sound $074D, $20). Deciding ($01220E) picks a move
 * ($00F11A, $00F212, $00F0E0), a walk past, a count to an attack, or a
 * grab of a free target on the floor nearer than $28 (state $0C on it).
 * Without a strict target it goes for any ($00F234): faces it, +$D0 2, a
 * way at distance $80 ($00F5B2) with speed +$D6 = $0C, then walks; with
 * none it stands. The pass reads no register it leaves.
 */
void sor2_kind36_walk_state(uint32_t self) {
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        if (sor2_r16(t.target + OBJ_HEIGHT) == 0u) {
            sor2_w8(self + OBJ_LEAP, 0u);
        } else if (sor2_r8(self + OBJ_LEAP) == 0u && t.dx < 0x50u && t.dy < 0x0Cu) {
            sor2_w8(self + OBJ_LEAP, 1u);
            if ((uint8_t)sor2_random_below(0x64u) < sor2_r8(self + OBJ_LEAP_CHANCE)) {
                sor2_w8(self + OBJ_LEAP, 0u);
                leap(self);
                return;
            }
        }
        by_move(self, t);
        return;
    }
    const sor2_target_t any = sor2_pick_target(self);
    if (!any.found) {
        stand(self);
        return;
    }
    sor2_face_target_every8(self, any.dirs);
    sor2_w16(self + OBJ_COUNT, 2u);
    const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x80u);
    if (!so.found || (so.way & 0x8000u) != 0u) {
        stand(self);
        return;
    }
    sor2_w16(self + OBJ_WAY, so.way);
    sor2_w16(self + OBJ_SPEED, 0x0Cu);
    walk(self);
}
