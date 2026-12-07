/*
 * Enemy kind $30 (table $01E674): its walking state (M2.2c).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_ANIM_16 = 0x16u,   /* word: the animation's step */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_X = 0x20u,         /* word */
    OBJ_Y = 0x24u,         /* word */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: can be hit */
    OBJ_C0 = 0xC0u,        /* word */
    OBJ_C2 = 0xC2u,        /* word */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_DRAW_FC = 0xFCu,   /* byte: move kind 9's counter base and range */
    CAMERA_X = 0xFFFFFC22u, /* word */
    CAMERA_Y = 0xFFFFFC26u, /* word */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    SOUND_STEP = 0x0230u,
    SOUND_THROW = 0x0232u,
    WALK_ANIM = 2u,
};

static void set_anim(uint32_t self, uint16_t anim) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0x01u) | anim));
}

/* $01EB1E: decide anew from where the target ($00F342, strict) is: none,
 * move kind 0 ($00F11A); |dX| + |dY| above $B8, kind 6 ($00F212); within
 * 7 in depth and able to be hit, kind 9 (+$D0 from +$FC) nearer than $3A
 * across, else kind 8 (+$D6 $10, the way 0 or 4 by bit 1 of the target's
 * bits, or of $FFFC11 within 1 in depth, +$D0 $0F + a random number below
 * $14); otherwise $00F0E0's draw, and kind $0A (+$D6 $20, +$D0 $64)
 * when it draws none. */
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
    if (t.dy <= 7u && (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) != 0u) {
        if (t.dx < 0x3Au) {
            sor2_w16(self + OBJ_MOVE, 9u);
            const uint8_t base = sor2_r8(self + OBJ_DRAW_FC);
            sor2_w16(self + OBJ_MOVE_D0, (uint8_t)(sor2_random_below8(base) + base));
            return;
        }
        sor2_w16(self + OBJ_MOVE, 8u);
        sor2_w16(self + OBJ_MOVE_D6, 0x10u);
        const uint16_t d1 = t.dy > 1u ? t.dirs : sor2_r8(FRAME_COUNT);
        sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d1 & 2u) * 2u));
        sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
        return;
    }
    if (!sor2_enemy_choose_move(self)) return;
    sor2_w16(self + OBJ_MOVE, 0x0Au);
    sor2_w16(self + OBJ_MOVE_D6, 0x20u);
    sor2_w16(self + OBJ_MOVE_D0, 0x64u);
}

/* $01E9B2: count the move down; below zero, decide anew. */
static void count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    if ((n & 0x8000u) != 0u) decide(self);
}

/* $01E996: stand. */
static void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self);
}

/* $01EAE0: one step of the walk ($00EFA0, animation 2). */
static void walk(uint32_t self) {
    (void)sor2_enemy_walk_step(self, WALK_ANIM);
    count_down(self);
}

/* $01EAC6: while walking, a target that can be hit, within 7 in depth
 * and nearer than $3A across makes it decide anew. */
static void check(uint32_t self, const sor2_target_t *t) {
    if ((sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) != 0u && t->dy <= 7u && t->dx < 0x3Au) {
        decide(self);
        return;
    }
    walk(self);
}

/* $01E9EA, move kind $0A: walk off toward the edge of the screen. With
 * the screen X x ($FFFC22 + X, signed) at $30 to $38 or $108 to $110 (or
 * just $38 or $108) it checks the depth: at most 8 below the line
 * $FFFC26 + $A0 it turns (left at x up to $A0), +$CE = 0, +$D0 = $10,
 * +$C0 = 0, +$C2 = 1, state $24 and the animation $1C; else it walks way
 * 0. Elsewhere it walks way 1 (x below $30, or between $A0 and $108) or
 * 7. */
static void walk_off(uint32_t self) {
    const int16_t x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    uint16_t way;
    bool edge;
    if (x < 0x38) {
        edge = x > 0x30;
        way = 1u;
    } else if (x == 0x38 || x == 0x108) {
        edge = true;
        way = 0u;
    } else if (x > 0x108) {
        edge = x < 0x110;
        way = 7u;
    } else {
        edge = false;
        way = x > 0xA0 ? 1u : 7u;
    }
    if (edge) {
        const int16_t below = (int16_t)(uint16_t)(sor2_r16(CAMERA_Y) + 0xA0u - sor2_r16(self + OBJ_Y));
        if (below <= 8) {
            const uint16_t left = x > 0xA0 ? 0u : 1u;
            sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | left));
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0x10u);
            sor2_w16(self + OBJ_C0, 0u);
            sor2_w16(self + OBJ_C2, 1u);
            sor2_w16(self + OBJ_STATE, 0x24u);
            set_anim(self, 0x1Cu);
            return;
        }
        way = 0u;
    }
    sor2_w16(self + OBJ_MOVE_D2, way);
    walk(self);
}

/* $01E8D8: the move kind +$CE's code (the word offsets at $01E8E6), with
 * the target `t` as $00F342 (or, after kind 7, $00F234) left it. */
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
            /* $01E8FC: move kind 5, a new pick (which kind 5 does not read) */
            sor2_enemy_move5(self);
            (void)sor2_pick_target(self);
            continue;
        case 8u:
            walk(self);
            return;
        case 9u: {
            const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
            sor2_w16(self + OBJ_MOVE_D0, n);
            if ((n & 0x8000u) == 0u) return;
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x30u);
            sor2_sound_request(SOUND_THROW);
            return;
        }
        case 0x0Au:
            walk_off(self);
            return;
        default:
            /* The original reads an offset past its eleven-entry table. */
            sor2_outside_slice(0x01E8E4u);
            return;
        }
    }
}

/*
 * @routine $01E8BC
 *
 * The walking state of kind $30: the hit and hold reactions first
 * ($00541A, $00552C; either taken ends the frame). With a target that
 * can be hit ($00F342) it faces it every eighth frame ($00F06A) and runs
 * its move kind +$CE: 0 stand, 1 walk and check, 2 to 4 a way to the
 * target ($00F496, $00F5B2 with base +$D4, $00F520 with +$D4) then walk
 * and check, 5 and 6 a way from it or turned by +$D4 then walk, 7 kind
 * 5 ($00F1E8) and a new pick ($00F234) then kind 5's code, 8 walk, 9
 * count down then throw (state $16, animation $30, sound $0232), $0A
 * walk off toward the screen's edge. Walking (way +$D2, animation 2) and
 * standing count +$D0 down and decide anew below zero ($01EB1E). Without
 * such a target it goes for any ($00F234) not in state 8 or $0A: faces
 * it, +$D0 = 2, a way at distance $60 by $00F5B2 (standing when there is
 * none), +$D6 = $0C, then walks. With none at all it shows animation 8
 * (frame $13 when it was not already showing it), and on frame $12 of
 * step 1 requests sound $0230. The dispatcher reads no register it
 * leaves.
 */
void sor2_kind30_walk_state(uint32_t self) {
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
        const uint16_t state = sor2_r16(any.target + OBJ_STATE);
        if (state != 8u && state != 0x0Au) {
            sor2_face_target_every8(self, any.dirs);
            sor2_w16(self + OBJ_MOVE_D0, 2u);
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, 0x60u);
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
            walk(self);
            return;
        }
    }
    if ((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) != 8u) {
        sor2_w16(self + OBJ_FRAME, 0x13u);
        set_anim(self, 8u);
    }
    if (sor2_r16(self + OBJ_FRAME) == 0x12u && sor2_r16(self + OBJ_ANIM_16) == 1u) sor2_sound_request(SOUND_STEP);
}
