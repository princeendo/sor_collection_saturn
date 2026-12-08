/*
 * Enemy kind $26 (state table $012948, Stage 4 on, M2.2c): state 4,
 * walking about, deciding its moves and grabbing a player.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_X = 0x02u,         /* long: the screen X */
    OBJ_Y = 0x06u,         /* long: the screen Y */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte; bit 0 */
    OBJ_SHADOW_X = 0x20u,  /* long (its word: the whole part) */
    OBJ_SPEED_X = 0x40u,   /* long */
    OBJ_SPEED_Y = 0x44u,   /* long */
    OBJ_HIT = 0x49u,       /* byte; bit 0 side, 4 held, 5 holding, 7 can be hit */
    OBJ_HEIGHT = 0x5Eu,    /* long (its word: the whole part) */
    OBJ_HELD = 0x86u,      /* long: the object it holds */
    OBJ_HOLDER = 0x8Au,    /* long: the object holding it */
    OBJ_CHAIN = 0xC1u,     /* byte: attacks of a chain so far */
    OBJ_LANDED = 0xC2u,    /* byte */
    OBJ_THROW = 0xC3u,     /* byte */
    OBJ_C6 = 0xC6u,        /* byte */
    OBJ_C7 = 0xC7u,        /* byte */
    OBJ_C8 = 0xC8u,        /* byte */
    OBJ_CRY = 0xCBu,       /* byte: frames until the next cry */
    OBJ_CC = 0xCCu,        /* byte */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_COUNT = 0xD0u,     /* word: the move's frames left */
    OBJ_WAY = 0xD2u,       /* word: the way it walks */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's parameter */
    OBJ_SPEED = 0xD6u,     /* word: the walk's speed */
    OBJ_LEVEL = 0xDFu,     /* byte */
    OBJ_FAR_CHANCE = 0xFEu, /* byte */
    OBJ_NEAR_CHANCE = 0xFFu, /* byte */
    STAGE = 0xFFFFFC42u,   /* word */
    LEVEL = 0xFFFFFC6Au,   /* word: probably the difficulty (Hypothesis; 4 on every route) */
    SCROLL_X = 0xFFFFFC22u, /* word */
    PAD_BITS = 0xFFFFFC11u, /* byte */
    CRY_TIME = 0xB4u,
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

/* $012E40: +$C2, the move kind and its count cleared. */
static void end_move(uint32_t self) {
    sor2_w8(self + OBJ_LANDED, 0u);
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
}

/* $012F76: the count, 2 or 3. */
static void short_count(uint32_t self) {
    sor2_w16(self + OBJ_COUNT, (uint16_t)(sor2_random_below(2u) + 2u));
}

/* $012ED8: walk past (kind 8 at speed $10) one way or the other (bit 1 of
 * the bits, or of $FFFC11 when within 1 in depth) for $0F-$22 frames. */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_SPEED, 0x10u);
    const uint8_t bits = t->dy <= 1u ? sor2_r8(PAD_BITS) : t->dirs;
    sor2_w16(self + OBJ_WAY, (uint16_t)((bits & 2u) * 2u));
    sor2_w16(self + OBJ_COUNT, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* The holder `self` and the held `obj` link up: +$86 and +$8A. */
static void link_hold(uint32_t self, uint32_t obj) {
    sor2_w32(self + OBJ_HELD, obj);
    sor2_w32(self + OBJ_HOLDER, 0u);
    sor2_w32(obj + OBJ_HOLDER, self);
    sor2_w32(obj + OBJ_HELD, 0u);
}

/* The held side: +$49 bit 0 set when `side` is 0. */
static void held_side(uint32_t obj, uint16_t side) {
    clr8(obj + OBJ_HIT, 0x01u);
    if ((side & 1u) == 0u) or8(obj + OBJ_HIT, 0x01u);
}

static void decide_from(uint32_t self, const sor2_target_t *t, bool from_top);

/* $01302E: with $FFFC6A below 4, grab any target that is free and on the
 * floor ($00F234), set to throw it (+$C3 $16 by a chance under $32 of
 * $64, a pull of $22; else $32 and +$C3 0) and pull it close. */
static void grab_any(uint32_t self) {
    const sor2_target_t t = sor2_pick_target(self);
    const uint32_t obj = t.target;
    if ((sor2_r8(obj + OBJ_HIT) & 0x30u) != 0u || sor2_r16(obj + OBJ_HEIGHT) != 0u) {
        decide_from(self, &t, false);
        return;
    }
    set_anim(obj, 0x0Cu);
    sor2_w16(obj + OBJ_STATE, 0x0Cu);
    const uint16_t chance = sor2_random_below8(0x64u);
    uint32_t pull;
    if ((uint8_t)chance >= 0x32u) {
        pull = 0x32u;
        sor2_w8(self + OBJ_THROW, 0u);
    } else {
        pull = 0x22u;
        sor2_w8(self + OBJ_THROW, 0x16u);
    }
    held_side(obj, t.dirs);
    or8(self + OBJ_HIT, 0x20u);
    or8(obj + OBJ_HIT, 0x10u);
    link_hold(self, obj);
    sor2_w32(self + OBJ_SPEED_Y, sor2_r32(obj + OBJ_Y) - sor2_r32(self + OBJ_Y) + 0x00020000u);
    uint32_t dx = sor2_r32(obj + OBJ_X) - sor2_r32(self + OBJ_X);
    dx = (int32_t)dx >= 0 ? dx - (pull << 16) : dx + (pull << 16);
    sor2_w32(self + OBJ_SHADOW_X, sor2_r32(self + OBJ_SHADOW_X) + dx);
    const uint16_t ox = sor2_r16(obj + OBJ_SHADOW_X);
    const uint16_t sx = sor2_r16(self + OBJ_SHADOW_X);
    const int16_t screen = (int16_t)(uint16_t)(sor2_r16(SCROLL_X) + sx);
    if (screen <= 0x38) {
        if (sx <= ox) sor2_w16(self + OBJ_SHADOW_X, (uint16_t)(ox + pull));
    } else if (screen >= 0x108) {
        if (sx >= ox) sor2_w16(self + OBJ_SHADOW_X, (uint16_t)(ox - pull));
    }
    if (sor2_r16(self + OBJ_SHADOW_X) <= ox) {
        or8(self + OBJ_FACING, 0x01u);
    } else {
        clr8(self + OBJ_FACING, 0x01u);
    }
    const uint16_t face = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 0xFFFEu) | face));
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_COUNT, 0u);
    sor2_w16(self + OBJ_STATE, sor2_r8(self + OBJ_THROW) != 0u ? 0x24u : 0x26u);
    set_anim(self, 0x30u);
}

/* $012F88: grab the strict target when it can be hit, is free and on the
 * floor (with $FFFC6A 4 or more; below 4, probably an easier difficulty,
 * grab_any); then its hold reaction starts ($00552C). Else on from
 * $012EB4. */
static void grab(uint32_t self, const sor2_target_t *t) {
    if (sor2_r16(LEVEL) < 4u) {
        grab_any(self);
        return;
    }
    const uint32_t obj = t->target;
    const uint8_t hit = sor2_r8(obj + OBJ_HIT);
    if ((hit & 0x80u) == 0u || (hit & 0x30u) != 0u || sor2_r16(obj + OBJ_HEIGHT) != 0u) {
        decide_from(self, t, false);
        return;
    }
    held_side(obj, sor2_r8(self + OBJ_FACING));
    or8(self + OBJ_HIT, 0x20u);
    or8(obj + OBJ_HIT, 0x10u);
    clr8(self + OBJ_HIT, 0x80u);
    clr8(obj + OBJ_HIT, 0x80u);
    link_hold(self, obj);
    set_anim(obj, 0x0Eu);
    sor2_w16(obj + OBJ_STATE, 0x0Eu);
    const uint16_t face = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u);
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 0xFFFEu) | face));
    sor2_w16(self + OBJ_COUNT, 6u);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $012F58: kind $0C, then the move draw unless a chance under +$FF of $64
 * comes up (count 0). */
static void near_attack(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0x0Cu);
    if ((uint8_t)sor2_random_below8(0x64u) > sor2_r8(self + OBJ_NEAR_CHANCE)) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    sor2_w16(self + OBJ_COUNT, 0u);
}

/* $012E92 (`from_top`) or $012EB4: by the distance D0, the across
 * distance D2 and chances. */
static void decide_from(uint32_t self, const sor2_target_t *t, bool from_top) {
    if (from_top) {
        if (t->dist <= 0x14u && (uint8_t)sor2_random_below8(0x64u) <= 0x0Au) {
            sor2_w16(self + OBJ_MOVE, 0x0Bu);
            short_count(self);
            return;
        }
        if (t->dist <= 0x23u) {
            grab(self, t);
            return;
        }
    }
    if (t->dist <= 0x3Cu) { /* $012F0C */
        const uint16_t r = sor2_random_below8(0x64u);
        sor2_w16(self + OBJ_MOVE, 9u);
        if (r > 0x28u) {
            short_count(self);
        } else {
            (void)sor2_enemy_choose_move(self);
        }
        return;
    }
    if (t->dx <= 0x64u) {
        walk_past(self, t);
        return;
    }
    if (t->dx <= 0x82u) {
        near_attack(self);
        return;
    }
    if (t->dist > 0xB4u) {
        walk_past(self, t);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0x0Au); /* $012F26 */
    if ((uint8_t)sor2_random_below8(0x64u) <= sor2_r8(self + OBJ_FAR_CHANCE)) {
        short_count(self);
    } else {
        (void)sor2_enemy_choose_move(self);
    }
}

/* $012E4E: decide anew from where the strict target ($00F342) is. */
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
    if ((sor2_r8(t.target + OBJ_HIT) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dy > 7u) {
        if (t.dy <= 0x0Eu && t.dx > 0x64u && t.dx <= 0x82u) {
            near_attack(self);
        } else {
            (void)sor2_enemy_choose_move(self);
        }
        return;
    }
    decide_from(self, &t, true);
}

/* $012D20: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    if (!count_left(self)) decide(self);
}

/* $012D04: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    count_down(self);
}

/* $012DAC: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/* $012D92: a target that can be hit, within 6 in depth and nearer than
 * $A0 across, makes it decide anew; otherwise it walks. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_HIT) & 0x80u) != 0u && t->dy <= 6u && t->dx < 0xA0u) {
        decide(self);
        return;
    }
    walk(self);
}

/* $012C62: the move kind +$CE's code (the word offsets at $012C70). */
static void by_move(uint32_t self, sor2_target_t t) {
    for (;;) {
        switch (sor2_r16(self + OBJ_MOVE)) {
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
        case 7u: /* $012C8C: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: /* $012DBA */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x32u);
            end_move(self);
            return;
        case 0x0Au: /* $012DD8 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x2Cu);
            set_anim(self, 0x3Cu);
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_COUNT, (uint16_t)(0x12u - sor2_r8(self + OBJ_LEVEL)));
            return;
        case 0x0Bu: /* $012E06 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x1Eu);
            set_anim(self, 0x3Au);
            sor2_w8(self + OBJ_CHAIN, 0u);
            sor2_w8(self + OBJ_LANDED, 0u);
            end_move(self);
            return;
        case 0x0Cu: /* $012E28 */
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x20u);
            set_anim(self, 0x42u);
            end_move(self);
            return;
        case 0x0Du: /* $012F88 */
            grab(self, &t);
            return;
        default: {
            const uint32_t at = 0x012C70u + (uint32_t)(int32_t)(int16_t)(uint16_t)(sor2_r16(self + OBJ_MOVE) * 2u);
            sor2_outside_slice(at + (uint32_t)(int32_t)(int16_t)sor2_be16(sor2_data(at, 2u)));
            return;
        }
        }
    }
}

/* $012CE2, $012CF4: unless +$CB is still counting, +$CB = $B4 and the
 * stage 6 sounds ($013A34; they leave D1 0). Returns the bits for the
 * facing after it. */
static uint16_t cry(uint32_t self, uint16_t dirs) {
    if (sor2_r8(self + OBJ_CRY) != 0u) return dirs;
    sor2_w8(self + OBJ_CRY, CRY_TIME);
    if (sor2_r16(STAGE) == 6u) dirs = 0u;
    sor2_kind26_stage6_sounds();
    return dirs;
}

/*
 * @routine $012C00
 *
 * Kind $26's state 4, walking about: +$CC = $0F, +$CB counted down to 0,
 * the hit and hold reactions ($00541A, $00552C; taken: nothing more),
 * +$C6 = 4, +$C7 and +$C8 0. With a strict target ($00F342) it faces it
 * every eighth frame ($00F06A); outside a chain (+$C1 0) a target that
 * can be hit, within $0E in depth, off the floor and nearer than $2D
 * across starts the chain's first attack (+$D0 0, kind $0B's code);
 * else it runs its move kind +$CE: 0 stand, 1 walk and check (decide
 * anew near a target), 2 to 4 a way to the target ($00F496, $00F5B2 with
 * +$D4, $00F520 with +$D4) then walk and check, 5 and 6 a way from it or
 * turned by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick ($00F234),
 * 8 walk, 9 to $0C count down to an attack (states $16, $2C, $1E, $20),
 * $0D grab. Deciding ($012E4E) picks a move ($00F0E0, $00F11A, $00F212),
 * a walk past, a count to an attack, or a grab of the target (it holds
 * it: states $0E, $0C on the target, $24 or $26 with $FFFC6A below 4).
 * Without a strict target it goes for any ($00F234; a target in state 6
 * or $0A makes it cry, $013A34, every $B4 frames): faces it, +$D0 2, a
 * way at distance $80 ($00F5B2) with speed +$D6 = $0C, then walks; with
 * none it cries likewise and stands. The pass reads no register it
 * leaves.
 */
void sor2_kind38_walk_state(uint32_t self) {
    sor2_w8(self + OBJ_CC, 0x0Fu);
    const uint8_t cry_time = sor2_r8(self + OBJ_CRY);
    if (cry_time != 0u) sor2_w8(self + OBJ_CRY, (uint8_t)(cry_time - 1u));
    if (sor2_hit_reaction(self) || sor2_hold_reaction(self)) return;
    sor2_w8(self + OBJ_C6, 4u);
    sor2_w8(self + OBJ_C7, 0u);
    sor2_w8(self + OBJ_C8, 0u);
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        if (sor2_r8(self + OBJ_CHAIN) == 0u && (sor2_r8(t.target + OBJ_HIT) & 0x80u) != 0u && t.dy <= 0x0Eu &&
            sor2_r32(t.target + OBJ_HEIGHT) != 0u && t.dx < 0x2Du) {
            sor2_w16(self + OBJ_COUNT, 0u);
            if (count_left(self)) return;
            sor2_w16(self + OBJ_STATE, 0x1Eu);
            set_anim(self, 0x3Au);
            sor2_w8(self + OBJ_CHAIN, 0u);
            sor2_w8(self + OBJ_LANDED, 0u);
            end_move(self);
            return;
        }
        by_move(self, t);
        return;
    }
    const sor2_target_t any = sor2_pick_target(self);
    if (!any.found) {
        (void)cry(self, 0u);
        stand(self);
        return;
    }
    uint16_t dirs = any.dirs;
    const uint16_t state = sor2_r16(any.target + OBJ_STATE);
    if (state == 6u || state == 0x0Au) dirs = cry(self, dirs);
    sor2_face_target_every8(self, dirs);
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
