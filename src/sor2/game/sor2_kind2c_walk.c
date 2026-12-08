/*
 * Enemy kind $2C (table $01D58E; M2.2c, Stage 7 on): its walking state
 * by move kind, and the state that starts it.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,        /* word */
    OBJ_SCREEN_Y = 0x06u,     /* long */
    OBJ_TILE = 0x0Au,         /* byte; bit 7: drawn in front */
    OBJ_ANIM = 0x0Eu,         /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,      /* word: the animation's step */
    OBJ_FRAME = 0x18u,        /* word: the animation frame */
    OBJ_ANIM_END = 0x1Eu,     /* byte; bit 0: the animation ended */
    OBJ_X = 0x20u,            /* word */
    OBJ_SPEED_X = 0x2Au,      /* long */
    OBJ_SPEED_Z = 0x2Eu,      /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,     /* byte; bit 7: can be hit */
    OBJ_HEIGHT = 0x5Eu,       /* long; its high word the height */
    OBJ_LIFE = 0x80u,         /* word */
    OBJ_LIVES = 0x82u,        /* word: the bars left */
    OBJ_JUMP_C4 = 0xC4u,      /* long: the bounce's rise */
    OBJ_GRIP = 0xC8u,         /* byte: the grip, from +$FE */
    OBJ_MOVE = 0xCEu,         /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,      /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,      /* word: the way */
    OBJ_MOVE_D4 = 0xD4u,      /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,      /* word: the speed */
    OBJ_FLAGS_DE = 0xDEu,     /* byte; bit 0, bit 4 */
    OBJ_LEVEL = 0xDFu,        /* byte: the difficulty level */
    OBJ_PARAMS = 0xE0u,       /* 32 bytes: the level's parameters */
    OBJ_DRAW_FC = 0xFCu,      /* byte: kind $0B's counter base and range */
    OBJ_DRAW_FD = 0xFDu,      /* byte: kinds $0C and $0D's */
    OBJ_GRIP_FE = 0xFEu,      /* byte */
    OBJ_ODDS_FF = 0xFFu,      /* byte: the odds of the swing (state $1E) */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    CAMERA_X = 0xFFFFFC22u,   /* word */
    LEVELS = 0x01D63Cu,       /* 32 bytes a level, 0 to $0A */
    SOUND_LAND = 0x0440u,
    SOUND_SHOTS = 0x074Eu,
    FREE_SHOTS = 4u,          /* effect slots the four shots need */
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* $00F162, a tail of $00F0E0: move kind 2. */
static void move2(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 2u);
    sor2_w16(self + OBJ_MOVE_D6, (uint8_t)(sor2_random_below8(sor2_r8(self + 0xEEu)) + sor2_r8(self + 0xEDu)));
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + 0xECu));
}

/* $01DB56: walk past the target for a while (move kind 8): +$D6 $10,
 * the way 0 or 4 by bit 1 of the target's bits `dirs` (of $FFFC11
 * within 1 in depth), +$D0 $0F + a random number below $14. */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, 0x10u);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* Move kinds $0B and $0C: +$D0 the byte at `base` plus a random number
 * below it. */
static void draw_kind(uint32_t self, uint16_t kind, uint32_t base) {
    sor2_w16(self + OBJ_MOVE, kind);
    const uint8_t b = sor2_r8(self + base);
    sor2_w16(self + OBJ_MOVE_D0, (uint8_t)(sor2_random_below8(b) + b));
}

/*
 * $01DAC0: decide anew. The animation is cleared (but its facing). Off
 * screen ($010F3E) move kind 6 ($00F212); with no target that can be hit
 * ($00F342) kind 1 ($00F130). From level 4 (+$DF), with no bars left and
 * the life at most $10: within $1E (|dX| + |dY|) it goes off ($01DD7E),
 * else kind 2 ($00F162). Farther than $B8: kind 6. Within 7 in depth and
 * able to be hit: nearer than $56 across, kind $0D (the target showing
 * animation $30 or up), else from level 5 kind $0C when the target is off
 * the ground (+$5E) and $0B otherwise; nearer than $78 kind $0D; from
 * level 2, nearer than $DC and on screen ($01A94C), a random byte below
 * +$FF swings (+$CE, +$D0 0, state $1E, animation $34); else kind 8.
 * Elsewhere $00F0E0 draws.
 */
static void decide(uint32_t self) {
    set_anim(self, 0u);
    if (sor2_kind44_off_screen(self)) {
        sor2_enemy_move6(self);
        return;
    }
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move1(self);
        return;
    }
    if (sor2_r8(self + OBJ_LEVEL) >= 4u && sor2_r16(self + OBJ_LIVES) == 0u && sor2_r16(self + OBJ_LIFE) <= 0x10u) {
        if (t.dist <= 0x1Eu) {
            sor2_kind2c_go_off_state(self);
            return;
        }
        move2(self);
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
    if (t.dx < 0x56u && sor2_r16(t.target + OBJ_ANIM) < 0x30u) {
        if (sor2_r8(self + OBJ_LEVEL) >= 5u && sor2_r16(t.target + OBJ_HEIGHT) != 0u) {
            draw_kind(self, 0x0Cu, OBJ_DRAW_FD);
        } else {
            draw_kind(self, 0x0Bu, OBJ_DRAW_FC);
        }
        return;
    }
    if (t.dx < 0x78u) {
        sor2_w16(self + OBJ_MOVE, 0x0Du);
        sor2_w16(self + OBJ_MOVE_D0, sor2_random_below8(sor2_r8(self + OBJ_DRAW_FD)));
        return;
    }
    if (sor2_r8(self + OBJ_LEVEL) >= 2u && t.dx < 0xDCu && !sor2_off_screen_x(self) &&
        (uint8_t)sor2_random() < sor2_r8(self + OBJ_ODDS_FF)) {
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w16(self + OBJ_STATE, 0x1Eu);
        set_anim(self, 0x34u);
        return;
    }
    walk_past(self, &t);
}

/* $01D888: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $01D86C: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $01D924: a bounce ($01DC8C), then the count. */
static void bounce(uint32_t self) {
    sor2_kind44_bounce(self);
    count_down(self);
}

/* $01D8FA: on screen ($010F3E), on the ground (+$5E) and with a target
 * that can be hit within 7 in depth and nearer than $DC across, decide
 * anew; else bounce. (With no target the 68000 has |dY| $FFFF here.) */
static void check(uint32_t self, const sor2_target_t *t) {
    if (!sor2_kind44_off_screen(self) && sor2_r16(self + OBJ_HEIGHT) == 0u && t->found &&
        (sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 7u && t->dx < 0xDCu) {
        decide(self);
        return;
    }
    bounce(self);
}

/* $01DA08 (kind 9), $01DA58 (kind $0A): the bounce in the air. When its
 * animation ended (+$1E bit 0) decide anew. On frame 4 (kind $0A: 6 to
 * $0A) the speeds are kept (+$40, +$44), +$C4 grows by $4000 and is added
 * to the height +$5E (the old +$C4); landing (not negative) the height is
 * cleared, +$16 = 1 and sound $0440. (Kind $0A also sets +$16 on frame
 * $12 when +$C4 is not negative: its frames there are 6 to $0A, so
 * never.) */
static void in_air(uint32_t self, bool big) {
    if ((sor2_r8(self + OBJ_ANIM_END) & 0x01u) != 0u) {
        decide(self);
        return;
    }
    const uint16_t frame = sor2_r16(self + OBJ_FRAME);
    if (big ? (frame > 0x0Au || frame < 6u) : frame != 4u) return;
    sor2_w32(self + OBJ_LAST_SPEED_X, sor2_r32(self + OBJ_SPEED_X));
    sor2_w32(self + OBJ_LAST_SPEED_Y, sor2_r32(self + OBJ_SPEED_Z));
    const uint32_t rise = sor2_r32(self + OBJ_JUMP_C4);
    sor2_w32(self + OBJ_JUMP_C4, rise + 0x4000u);
    const uint32_t h = sor2_r32(self + OBJ_HEIGHT) + rise;
    sor2_w32(self + OBJ_HEIGHT, h);
    if ((h & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM_16, 1u);
    sor2_sound_request(SOUND_LAND);
}

/* $01D92C, $01D970, $01D9B4 (kinds $0B to $0D): count down; past zero,
 * with four effect slots free ($00E390; fewer: decide anew) shoot the
 * chain ($01D9F0): kinds $0B and $0C state $18 and $1A with animations
 * $30 and $32 and sound $074E; kind $0D state $1C, animation $36, +$D0 =
 * $200 and +$D2 = 0. Returns at once while counting. */
static void shoot(uint32_t self, uint16_t kind) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) == 0u) return;
    if (sor2_count_free_effects() < FREE_SHOTS) {
        decide(self);
        return;
    }
    sor2_kind44_add_shots(self);
    sor2_w16(self + OBJ_MOVE, 0u);
    if (kind == 0x0Du) {
        sor2_w16(self + OBJ_MOVE_D0, 0x200u);
        sor2_w16(self + OBJ_MOVE_D2, 0u);
        sor2_w16(self + OBJ_STATE, 0x1Cu);
        set_anim(self, 0x36u);
        return;
    }
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, kind == 0x0Bu ? 0x18u : 0x1Au);
    set_anim(self, kind == 0x0Bu ? 0x30u : 0x32u);
    sor2_sound_request(SOUND_SHOTS);
}

/* $01D834: the move kind +$CE's code (the word offsets at $01D842), with
 * the target `t` as $00F234 left it. */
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
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, &t);
            return;
        case 3u: {
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            check(self, &t);
            return;
        }
        case 4u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            check(self, &t);
            return;
        case 5u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            bounce(self);
            return;
        case 6u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            bounce(self);
            return;
        case 7u:
            /* $01D85E: move kind 5 and a new pick, then kind 5's code */
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u:
            bounce(self);
            return;
        case 9u:
            in_air(self, false);
            return;
        case 0x0Au:
            in_air(self, true);
            return;
        case 0x0Bu:
        case 0x0Cu:
        case 0x0Du:
            shoot(self, sor2_r16(self + OBJ_MOVE));
            return;
        default:
            /* The original reads an offset past its fourteen-entry table. */
            sor2_outside_slice(0x01D840u);
            return;
        }
    }
}

/*
 * @routine $01D812
 *
 * The walking state of kind $2C (state 2): +$C8 = +$FE; the hit and hold
 * reactions ($00541A, $00552C; either taken ends the frame). With a
 * target ($00F234) it faces it every eighth frame ($00F06A); then its
 * move kind +$CE: 0 stand, 1 to 4 a way (none, $00F496, $00F5B2 with
 * base +$D4, $00F520 with +$D4) then a check that may decide anew, 5 and
 * 6 a way from it or turned by +$D4, 7 kind 5 ($00F1E8) and a new pick
 * then kind 5's code, 8 a bounce ($01DC8C); 5, 6 and 8 bounce and count
 * +$D0 down (below zero: decide anew, $01DAC0). 9 and $0A the bounce in
 * the air, $0B to $0D count down then shoot the chain. The dispatcher
 * reads no register it leaves.
 */
void sor2_kind2c_walk_state(uint32_t self) {
    sor2_w8(self + OBJ_GRIP, sor2_r8(self + OBJ_GRIP_FE));
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target(self);
    if (t.found) sor2_face_target_every8(self, t.dirs);
    by_move(self, t);
}

/*
 * @inside $01E59C, kind $2C's state $26 handler, which the start state's
 * $01D80E branches into: dropping in: +$DE bit 0 and +$0A bit 7 cleared,
 * state $28, animation 6, the speeds +$2A and +$2E cleared. Checked by
 * $01D5DE's sweep of +$CE 3 (no route sets it). The dispatcher reads no
 * register it leaves.
 */
void sor2_kind2c_drop_in_state(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
    sor2_w8(self + OBJ_TILE, (uint8_t)(sor2_r8(self + OBJ_TILE) & ~0x80u));
    sor2_w16(self + OBJ_STATE, 0x28u);
    set_anim(self, 6u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
}

/*
 * @inside $01E576, kind $2C's state $24 handler, which the start state's
 * $01D7E2 branches into: lurking: at a screen X ($FFFC22 + X, signed)
 * below $10, or with a target ($00F234) within $50 across, it drops in
 * ($01E59C); else +$DE bit 4 is set. Checked by $01D5DE's sweeps of +$CE
 * 2 (no route sets it). The dispatcher reads no register it leaves.
 */
void sor2_kind2c_lurk_state(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (x < 0x10) {
        sor2_kind2c_drop_in_state(self);
        return;
    }
    const sor2_target_t t = sor2_pick_target(self);
    if (t.found && t.dx <= 0x50u) {
        sor2_kind2c_drop_in_state(self);
        return;
    }
    sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) | 0x10u));
}

/* $01D7BA, $01D7E6: up out of sight (+$5E = $FF000000, added to +$06
 * too), +$0A bit 7 set, the animation cleared and `state`. */
static void hide_above(uint32_t self, uint16_t state) {
    sor2_w32(self + OBJ_HEIGHT, 0xFF000000u);
    sor2_w32(self + OBJ_SCREEN_Y, sor2_r32(self + OBJ_SCREEN_Y) + 0xFF000000u);
    sor2_w8(self + OBJ_TILE, (uint8_t)(sor2_r8(self + OBJ_TILE) | 0x80u));
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, 0u);
}

/*
 * @routine $01D5DE
 *
 * Kind $2C's state $14, its start: the 32 bytes of its level (+$DF, at
 * most $0A) at $01D63C + level * 32 become +$E0 to +$FF. Then +$CE
 * (cleared) says how it starts: 1 waits ($01D79C: +$DE bit 0 cleared,
 * state $16, animation 0, then $00E63E); 2 and 3 hide above ($01D7BA,
 * $01D7E6) and lurk (state $24, $01E576) or drop in (state $26,
 * $01E59C) at once; anything else walks ($01D620: +$DE bit 0 cleared,
 * state 2, animation 0, then $01D812). No route starts it with +$CE 1 to
 * 3. The dispatcher reads no register it leaves.
 */
void sor2_kind2c_start_state(uint32_t self) {
    const uint8_t level = sor2_r8(self + OBJ_LEVEL) > 0x0Au ? 0x0Au : sor2_r8(self + OBJ_LEVEL);
    const uint8_t *src = sor2_data(LEVELS + (uint32_t)level * 32u, 32u);
    for (unsigned i = 0; i < 32u; i++) sor2_w8(self + OBJ_PARAMS + i, src[i]);
    const uint8_t how = (uint8_t)sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    switch (how) {
    case 1u:
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
        sor2_w16(self + OBJ_STATE, 0x16u);
        set_anim(self, 0u);
        sor2_enemy_wait_wake(self);
        return;
    case 2u:
        hide_above(self, 0x24u);
        sor2_kind2c_lurk_state(self);
        return;
    case 3u:
        hide_above(self, 0x26u);
        sor2_kind2c_drop_in_state(self);
        return;
    default:
        sor2_w8(self + OBJ_FLAGS_DE, (uint8_t)(sor2_r8(self + OBJ_FLAGS_DE) & ~0x01u));
        sor2_w16(self + OBJ_STATE, 2u);
        set_anim(self, 0u);
        sor2_kind2c_walk_state(self);
        return;
    }
}
