/*
 * SoR2 native game logic: enemy kind $22 (table $01751C; M2.2c, Stage 3
 * on) walking about, and how it picks a leap, a slide, a dash or a hold.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,        /* word */
    OBJ_ANIM = 0x0Eu,         /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,       /* byte: bit 0 */
    OBJ_SPEED_X = 0x2Au,      /* long */
    OBJ_SPEED_Z = 0x2Eu,      /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,     /* byte: bit 0 faces left (held), 4 held, 5 holding, 7 can be hit */
    OBJ_TIMER_50 = 0x50u,     /* word */
    OBJ_HEIGHT = 0x5Eu,       /* word: the height's whole part */
    OBJ_HOLDING = 0x86u,      /* long: the object it holds */
    OBJ_HELD_BY = 0x8Au,      /* long: the object holding it */
    OBJ_MOVE = 0xCEu,         /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,      /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,      /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,      /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,      /* word: the walk speed */
    OBJ_ODDS_E0 = 0xE0u,      /* bytes: the odds of standing, leaping, moving (of $64) */
    OBJ_ODDS_E1 = 0xE1u,
    OBJ_ODDS_E2 = 0xE2u,
    OBJ_SLIDE_SPEED = 0xFCu,  /* byte */
    OBJ_DASH_LIFT = 0xFDu,    /* byte */
    OBJ_ODDS_HOLD = 0xFEu,    /* byte */
    STATE_HELD = 0x0Eu,
    STATE_CHARGE = 0x18u,
    STATE_LEAP = 0x1Eu,
    STATE_SLIDE = 0x28u,
    STATE_DASH = 0x2Au,
    STATE_DUCK = 0x2Eu,
    STATE_KICK = 0x30u,
    SOUND_KICK = 0x020Fu,
    SOUND_SLIDE = 0x0434u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* @inside $00F0E0 (its tail $00F162; also copied in sor2_kind14_walk.c):
 * move kind 2, its speed +$D6 = +$ED + a random number below +$EE
 * ($00F686), +$D0 = +$EC. */
static void move2(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 2u);
    sor2_w16(self + OBJ_MOVE_D6,
             (uint8_t)(sor2_random_below8(sor2_r8(self + 0xEEu)) + sor2_r8(self + 0xEDu)));
    sor2_w16(self + OBJ_MOVE_D0, sor2_r8(self + 0xECu));
}

/* $0179A4: leap toward a random point ($017F6A; state $1E). */
static void leap(uint32_t self) {
    sor2_kind34_leap_aim(self);
    set_anim(self, 0x1Eu);
    sor2_w16(self + OBJ_STATE, STATE_LEAP);
}

/* $017890: stand (also $017886's, with +$D0 2 and move kind 0 first). */
static void stand(uint32_t self);

/* $0179E6: a flying kick (state $30, sound $020F). */
static void kick(uint32_t self) {
    set_anim(self, 0x36u);
    sor2_w16(self + OBJ_STATE, STATE_KICK);
    sor2_sound_request(SOUND_KICK);
}

/* $017978: by the odds at +$E0, +$E1 and +$E2 (a random number below $64
 * less each in turn): stand (move kind 0), leap, or move kind 2; with
 * the bits and dX together below $68, leap. */
static void by_odds(uint32_t self, const sor2_target_t *t) {
    if ((uint16_t)(t->dirs + t->dx) < 0x68u) {
        leap(self);
        return;
    }
    uint8_t r = (uint8_t)sor2_random_below(0x64u);
    if (r < sor2_r8(self + OBJ_ODDS_E0)) {
        sor2_enemy_move0(self);
        return;
    }
    r = (uint8_t)(r - sor2_r8(self + OBJ_ODDS_E0));
    if (r < sor2_r8(self + OBJ_ODDS_E1)) {
        leap(self);
        return;
    }
    r = (uint8_t)(r - sor2_r8(self + OBJ_ODDS_E1));
    if (r < sor2_r8(self + OBJ_ODDS_E2)) {
        move2(self);
        return;
    }
    leap(self);
}

/* $017B28: by the odds +$FE, take hold of the target (A0) from the front:
 * it is held (state $0E, animation $0E), facing as self; else stand with
 * +$D0 2 ($017886). */
static void take_hold(uint32_t self, uint32_t target) {
    if ((uint8_t)sor2_random() >= sor2_r8(self + OBJ_ODDS_HOLD)) {
        sor2_w16(self + OBJ_MOVE_D0, 2u);
        sor2_w16(self + OBJ_MOVE, 0u);
        stand(self);
        return;
    }
    clr8(target + OBJ_FLAGS_49, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) set8(target + OBJ_FLAGS_49, 0x01u);
    set8(self + OBJ_FLAGS_49, 0x20u);
    set8(target + OBJ_FLAGS_49, 0x10u);
    clr8(self + OBJ_FLAGS_49, 0x80u);
    clr8(target + OBJ_FLAGS_49, 0x80u);
    sor2_w32(self + OBJ_HOLDING, target);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w32(target + OBJ_HELD_BY, self);
    sor2_w32(target + OBJ_HOLDING, 0u);
    set_anim(target, 0x0Eu);
    sor2_w16(target + OBJ_STATE, STATE_HELD);
    sor2_w16(target + OBJ_ANIM,
             (uint16_t)((sor2_r16(target + OBJ_ANIM) & 0xFFFEu) | (sor2_r16(self + OBJ_ANIM) & 1u)));
    sor2_w16(self + OBJ_MOVE_D0, 6u);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* A target (A0) that can be held: can be hit, not held or holding, on
 * the ground and its +$50 0 ($017AC8, $017AFA). */
static bool holdable(uint32_t target) {
    const uint8_t f = sor2_r8(target + OBJ_FLAGS_49);
    return (f & 0x80u) != 0u && (f & 0x30u) == 0u && sor2_r16(target + OBJ_HEIGHT) == 0u &&
           sor2_r16(target + OBJ_TIMER_50) == 0u;
}

/* $017A08: a target far across ($58 to $104): one in animation $30 or
 * above makes it duck (state $2E); else half the time a slide (state
 * $28, sound $0434), else a dash (state $2A). */
static void far_move(uint32_t self, uint32_t target) {
    if (sor2_r16(target + OBJ_ANIM) >= 0x30u) {
        sor2_w16(self + OBJ_STATE, STATE_DUCK);
        set_anim(self, 0x3Au);
        return;
    }
    if (sor2_random() >= 0x8000u) {
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w32(self + OBJ_SPEED_X, ((uint32_t)sor2_r8(self + OBJ_SLIDE_SPEED) << 16) >> 4);
        sor2_w32(self + OBJ_SPEED_Z, 0x00003000u);
        set_anim(self, 0x38u);
        sor2_w16(self + OBJ_STATE, STATE_SLIDE);
        sor2_sound_request(SOUND_SLIDE);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    const uint32_t lift = sor2_random_below(0x2000u);
    sor2_w32(self + OBJ_SPEED_Z, lift + ((uint32_t)sor2_r8(self + OBJ_DASH_LIFT) << 8));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x1Eu) + 0x1Eu));
    if ((sor2_r8(self + OBJ_FACING) & 1u) == 0u) sor2_w32(self + OBJ_SPEED_Z, 0u - sor2_r32(self + OBJ_SPEED_Z));
    set_anim(self, 0x22u);
    sor2_w16(self + OBJ_STATE, STATE_DASH);
}

/* $01793E on: from the target's distances. */
static void by_distance(uint32_t self, const sor2_target_t *t) {
    if (t->dist > 0xF0u) {
        move2(self);
        return;
    }
    if (t->dy > 7u) {
        by_odds(self, t);
        return;
    }
    if (t->dx < 0x22u && holdable(t->target)) {
        take_hold(self, t->target);
        return;
    }
    /* $017956 */
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        by_odds(self, t);
    } else if (t->dx < 0x32u) {
        kick(self);
    } else if (t->dx < 0x58u) {
        /* $0179C8: a target on the ground: walk past (move kind 8) */
        if (sor2_r16(t->target + OBJ_HEIGHT) != 0u) {
            kick(self);
            return;
        }
        sor2_w16(self + OBJ_MOVE, 8u);
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(4u) + 2u));
    } else if (t->dx < 0x104u) {
        far_move(self, t->target);
    } else {
        by_odds(self, t);
    }
}

/* $017912: decide anew from where the strict target ($00F342) is. */
static void decide(uint32_t self) {
    if (sor2_off_screen_x(self)) {
        leap(self);
        return;
    }
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (t.dirs & 1u)));
    if (t.dist < 0x1Eu && holdable(t.target)) {
        take_hold(self, t.target);
        return;
    }
    by_distance(self, &t);
}

/* $0178AC: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $0178DA: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, 4u);
    count_down(self);
}

/*
 * @routine $01783C
 *
 * Kind $22 walking about: the hit and held reactions first ($00541A,
 * $00552C; either taken ends the frame). Without a strict target
 * ($00F342) it leaps toward a random point ($017F6A, state $1E). With
 * one it faces it every eighth frame ($00F06A) and runs its move kind
 * +$CE (the word offsets at $017866): 0 stand, 2 a way to the target
 * ($00F496) and walk, 6 that way turned by +$D4 and walk, 8 a charge
 * (state $18) when level (dY at most 7) and within $58 across, else by
 * the odds; 1, 3, 4, 5 and 7 decide at once. Standing and walking count
 * +$D0 down and decide anew below zero ($017912): off the screen a leap;
 * facing the strict target, a hold of a near one that can be held
 * (within $1E, or $22 across when level; by the odds +$FE, else stand),
 * move kind 2 beyond $F0, a kick (state $30) within $32 across, a walk
 * past within $58 of a target on the ground (else the kick), from $58
 * to $104 a duck, slide or dash, else by the odds at +$E0-+$E2. The
 * dispatcher reads no register it leaves.
 */
void sor2_kind34_walk_about_state(uint32_t self) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        leap(self);
        return;
    }
    sor2_face_target_every8(self, t.dirs);
    switch (sor2_r16(self + OBJ_MOVE)) {
    case 0u:
        stand(self);
        return;
    case 1u:
    case 3u:
    case 4u:
    case 5u:
    case 7u:
        decide(self);
        return;
    case 2u:
        sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
        walk(self);
        return;
    case 6u:
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
        walk(self);
        return;
    case 8u:
        if (t.dy > 7u || t.dx > 0x58u) {
            by_odds(self, &t);
            return;
        }
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w16(self + OBJ_STATE, STATE_CHARGE);
        set_anim(self, 0x32u);
        return;
    default:
        /* The original reads an offset past its nine-entry table. */
        sor2_outside_slice(0x017864u);
        return;
    }
}
