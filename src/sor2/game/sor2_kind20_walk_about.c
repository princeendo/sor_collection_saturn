/*
 * SoR2 native game logic: enemy kind $20 (table $0199C0; M2.2c, Stage 2
 * on) walking about, its state 2.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,        /* word */
    OBJ_ANIM = 0x0Eu,         /* word; bit 0: faces left */
    OBJ_SPEED_Z = 0x2Eu,      /* long */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,     /* byte: bit 7 can be hit */
    OBJ_HEIGHT = 0x5Eu,       /* word: the height's whole part */
    OBJ_SPEED_Y = 0xAAu,      /* long */
    OBJ_C5 = 0xC5u,           /* byte */
    OBJ_MOVE = 0xCEu,         /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,      /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,      /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,      /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,      /* word: the walk speed */
    OBJ_BOLD = 0xDFu,         /* byte: 0, or 1 and up (dives at a near target) */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    STAND_OFF = 0x80u,        /* $00F5B2's base without a strict target */
    WALK_SPEED = 0x0Cu,
    PAST_SPEED = 0x10u,
    ODDS_LOOK = 0xA0u,
    FAR = 0xB8u,
    NEAR = 0x10u,
    LEVEL_DY = 7u,
    DIVE_DX = 0x18u,
    SWOOP_DX = 0xC8u,
    DROP_DX = 0x64u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* $019F8A: dive at a target close by (state $28). */
static void dive(uint32_t self) {
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0x00008000u);
    set_anim(self, 0x1Eu);
    sor2_w16(self + OBJ_STATE, 0x28u);
}

/* $019ED6: walk past the target for a while (move kind 8). */
static void walk_past(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, PAST_SPEED);
    const uint16_t d1 = t->dy > 1u ? t->dirs : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) << 1));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $019F0A: a level target that can be hit, within $C8 across, self off
 * the ground: face it;
 * beyond $64 rise (state $24), else (bold) swoop (state $1E) or walk past. */
static void swoop(uint32_t self, const sor2_target_t *t) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (t->dirs & 1u)));
    if (t->dx > DROP_DX) {
        sor2_w16(self + OBJ_MOVE, 0u);
        sor2_w16(self + OBJ_MOVE_D0, 0u);
        sor2_w32(self + OBJ_SPEED_Z, 0x00010000u);
        set_anim(self, 0x1Eu);
        sor2_w16(self + OBJ_STATE, 0x24u);
        return;
    }
    if (sor2_r8(self + OBJ_BOLD) < 1u) {
        walk_past(self, t);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_Y, 0u - ((uint32_t)(uint16_t)(t->dx + 0x20u) << 16));
    if ((sor2_r16(self + OBJ_HEIGHT) & 0x8000u) == 0u) sor2_w32(self + OBJ_HEIGHT, 0xFFFFFFFFu);
    set_anim(self, 0x06u);
    sor2_w16(self + OBJ_STATE, 0x1Eu);
}

/* $019E64: decide anew from where the strict target ($00F342) is. */
static void decide(uint32_t self) {
    if (sor2_off_screen_x(self)) {
        sor2_enemy_move4(self);
        return;
    }
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        sor2_enemy_move0(self);
        return;
    }
    if (t.dist > FAR) {
        sor2_enemy_move6(self);
        return;
    }
    const bool bold = sor2_r8(self + OBJ_BOLD) >= 1u;
    if (bold && t.dist < NEAR) {
        dive(self);
        return;
    }
    if (t.dy > LEVEL_DY || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (bold && t.dx < DIVE_DX) {
        dive(self);
        return;
    }
    if (sor2_r16(self + OBJ_HEIGHT) == 0u) {
        (void)sor2_enemy_choose_move(self);
        return;
    }
    if (t.dx < SWOOP_DX) swoop(self, &t);
    else walk_past(self, &t);
}

/* $019D8E: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $019D6E: hover in place. */
static void stand(uint32_t self) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    sor2_kind32_hover(self);
    count_down(self);
}

/* $019E36: one step on its way, hovering. */
static void walk(uint32_t self) {
    sor2_kind32_walk_step(self);
    sor2_kind32_hover(self);
    count_down(self);
}

/* $019E00: while walking, now and then (random byte up to $A0) a target
 * that can be hit, with self on the screen and off the ground (+$5E not
 * 0), level (dY
 * at most 7) and within $C8 across makes it decide anew. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((uint8_t)sor2_random() <= ODDS_LOOK && (sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u &&
        !sor2_off_screen_x(self) && sor2_r16(self + OBJ_HEIGHT) != 0u && t->dy <= LEVEL_DY &&
        t->dx < SWOOP_DX) {
        decide(self);
        return;
    }
    walk(self);
}

/* $019D0A: the move kind +$CE's code (the word offsets at $019D18). */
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
            /* $019D2C: move kind 5, a new pick, and kind 5's code */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: {
            /* $019E42: count down, then state $16 */
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x34u);
            return;
        }
        default:
            /* The original reads an offset past its ten-entry table. */
            sor2_outside_slice(0x019D16u);
            return;
        }
    }
}

/*
 * @routine $019CE8
 *
 * State 2 of kind $20 (table $0199C0), flying about: +$C5 = $14, then the
 * hit and held reactions ($00541A, $00552C; either taken ends the frame).
 * With a strict target ($00F342) it faces it every eighth frame
 * ($00F06A) and runs its move kind +$CE (the word offsets at $019D18): 0
 * hover, 1 walk and check, 2 to 4 a way to the target ($00F496, $00F5B2
 * and $00F520 with base +$D4) then walk and check, 5 and 6 a way from it
 * or turned by +$D4 then walk, 7 kind 5 ($00F1E8) and a new pick
 * ($00F234) then kind 5's code, 8 walk, 9 count down to state $16. A
 * walk is a step ($019FAE) and the hover ($01A060); hovering and walking
 * count +$D0 down and decide anew below zero ($019E64: off the screen
 * move kind 4; from the strict target's distances move kinds 0, 6, a
 * dive (state $28), $00F0E0's pick, a rise (state $24), a swoop (state
 * $1E) or a walk past (kind 8)). Without a strict target it goes for any
 * ($00F234: faces it, +$D0 2, a way at distance $80 by $00F5B2, speed
 * $0C, then walk), or with none hovers. The dispatcher reads no register
 * it leaves.
 */
void sor2_kind20_walk_about_state(uint32_t self) {
    sor2_w8(self + OBJ_C5, 0x14u);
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
        stand(self);
        return;
    }
    sor2_face_target_every8(self, any.dirs);
    sor2_w16(self + OBJ_MOVE_D0, 2u);
    const sor2_stand_off_t so = sor2_enemy_stand_off(self, STAND_OFF);
    if (!so.found || (so.way & 0x8000u) != 0u) {
        stand(self);
        return;
    }
    sor2_w16(self + OBJ_MOVE_D2, so.way);
    sor2_w16(self + OBJ_MOVE_D6, WALK_SPEED);
    walk(self);
}
