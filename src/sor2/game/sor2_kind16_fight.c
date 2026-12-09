/*
 * Enemy kinds $16, $34 and $36 (table $01A976; M2.2c, Stage 3 on): state
 * 2, fighting (walking about, deciding, grabbing, taking an item, calling
 * two copies of itself), in three forms: kind $16, and kinds $34 and $36
 * while they hold their item; and state $14, which sets one up from its
 * level and its starting move.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_Z_POS = 0x06u,     /* long */
    OBJ_FLAGS_0A = 0x0Au,  /* byte; bit 7 */
    OBJ_KIND = 0x0Cu,      /* word */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,    /* byte; bit 0 */
    OBJ_X = 0x20u,         /* word: X in the stage */
    OBJ_Y = 0x24u,         /* word */
    OBJ_ITEM_Y = 0x28u,    /* word: the held item's height */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Z = 0x2Eu,   /* long */
    OBJ_FLAGS_32 = 0x32u,  /* byte; bit 0: holds an item (+$34) */
    OBJ_LINKED = 0x34u,    /* long */
    OBJ_HELD = 0x38u,      /* word: the held item's kind */
    OBJ_LAST_SPEED_X = 0x40u, /* long */
    OBJ_LAST_SPEED_Y = 0x44u, /* long */
    OBJ_FLAGS_49 = 0x49u,  /* byte; bit 0 hit from the left, 4 held, 5 holding, 7 can be hit */
    OBJ_50 = 0x50u,        /* word: nonzero: busy */
    OBJ_Z = 0x5Eu,         /* long; its high word: the height above the shadow */
    OBJ_HOLDING = 0x86u,   /* long */
    OBJ_HELD_BY = 0x8Au,   /* long */
    OBJ_ACCEL_X = 0xAAu,   /* long; a copy's: the object that called it */
    OBJ_MOVE = 0xCEu,      /* word: the move kind */
    OBJ_MOVE_D0 = 0xD0u,   /* word: the move's counter */
    OBJ_MOVE_D2 = 0xD2u,   /* word: the way to walk */
    OBJ_MOVE_D4 = 0xD4u,   /* word: the move's base */
    OBJ_MOVE_D6 = 0xD6u,   /* word: the walk speed */
    OBJ_FLAGS_DE = 0xDEu,  /* byte; bit 0 */
    OBJ_LEVEL = 0xDFu,     /* byte: the level, up to $0A */
    OBJ_PARAMS = 0xE0u,    /* 32 bytes: the level's parameters */
    FRAME_COUNT = 0xFFFFFC11u, /* byte */
    CAMERA_X = 0xFFFFFC22u,    /* word */
    PARAMS = 0x01AA84u,    /* 11 levels of 32 bytes */
    KIND_PLAIN = 0x16u,
    KIND_KNIFE = 0x34u,    /* holds a knife (item kind $44) */
    KIND_PIPE = 0x36u,     /* holds a pipe (item kind $42) */
    STAND_OFF_16 = 0xA0u,  /* $00F5B2's base without a strict target */
    STAND_OFF_HELD = 0x80u,
    WALK_ANIM = 0x04u,
    BUSY_ANIM = 0x4Au,
    LEAP_SOUND = 0x074Du,
    CALL_SOUND = 0x0231u,
    SWING_SOUND = 0x021Cu,
};

typedef enum { FORM_PLAIN, FORM_KNIFE, FORM_PIPE } form_t;

static void set_anim(uint32_t obj, uint16_t anim) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 0x01u) | anim));
}
static void set8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clr8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }

/* The byte at +$FC plus a random number below it ($00F686), as a word. */
static uint16_t draw_fc(uint32_t self) {
    return (uint8_t)(sor2_random_below8(sor2_r8(self + 0xFCu)) + sor2_r8(self + 0xFCu));
}

/* A random byte ($00F6B8) below the byte at `at` (CMP.B, BCS). */
static bool by_odds(uint32_t self, uint32_t at) {
    return (uint8_t)sor2_random() < sor2_r8(self + at);
}

/* Count +$D0 down: true when it went below zero. */
static bool counted_out(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_MOVE_D0) - 1u);
    sor2_w16(self + OBJ_MOVE_D0, n);
    return (n & 0x8000u) != 0u;
}

static void busy_anim(uint32_t self) {
    if (sor2_r16(self + OBJ_50) != 0u) set_anim(self, BUSY_ANIM);
}

static void decide(uint32_t self, form_t form);

/* $01ADFE (also $01B364, $01B738): while busy animation $4A; count +$D0
 * down, below zero decide anew. */
static void count_down(uint32_t self, form_t form) {
    busy_anim(self);
    if (counted_out(self)) decide(self, form);
}

/* $01ADE2: stand. */
static void stand(uint32_t self, form_t form) {
    set_anim(self, 0x00u);
    sor2_w32(self + OBJ_LAST_SPEED_Y, 0u);
    sor2_w32(self + OBJ_LAST_SPEED_X, 0u);
    count_down(self, form);
}

/* $01AEAE: one step of the walk ($00EFA0, animation 4). */
static void walk(uint32_t self, form_t form) {
    (void)sor2_enemy_walk_step(self, WALK_ANIM);
    count_down(self, form);
}

/* $01AE82: not busy, a target that can be hit and is close (kind $16:
 * dX + dY below $1A), or level (dY at most 7) within `reach` across makes
 * it decide anew; else walk. */
static void check(uint32_t self, form_t form, const sor2_target_t *t) {
    if (sor2_r16(self + OBJ_50) != 0u || (sor2_r8(t->target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        walk(self, form);
        return;
    }
    if (form == FORM_PLAIN && (uint16_t)(t->dx + t->dy) < 0x1Au) {
        decide(self, form);
        return;
    }
    if (t->dy > 7u) {
        walk(self, form);
        return;
    }
    const uint16_t reach = form == FORM_PIPE ? 0x64u : 0xC8u;
    if (t->dx < reach) {
        decide(self, form);
        return;
    }
    walk(self, form);
}

/* $01AFC0: move kind 1 ($00F130); while busy animation $4A. */
static void move1(uint32_t self) {
    sor2_enemy_move1(self);
    busy_anim(self);
}

/* $01B028: walk past for a while (move kind 8): the way from bit 1 of
 * `d1` (the caller's D1.W) when dY is above 1, else of $FFFC11. */
static void walk_past(uint32_t self, uint16_t dy, uint16_t d1) {
    sor2_w16(self + OBJ_MOVE, 8u);
    sor2_w16(self + OBJ_MOVE_D6, 0x10u);
    const uint16_t d = dy > 1u ? d1 : sor2_r8(FRAME_COUNT);
    sor2_w16(self + OBJ_MOVE_D2, (uint16_t)((d & 2u) * 2u));
    sor2_w16(self + OBJ_MOVE_D0, (uint16_t)(sor2_random_below(0x14u) + 0x0Fu));
}

/* $01B208: face as bit 0 of `dirs`, state $2A, animation 6. */
static void face_and_go(uint32_t self, uint16_t dirs) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | (dirs & 1u)));
    sor2_w16(self + OBJ_STATE, 0x2Au);
    set_anim(self, 0x06u);
}

/* $01B27A (also $01B648, $01B9D8): `copy` becomes a copy of `self` (its
 * 256 bytes), in state $36 with animation $4A, +$DE bit 0 set (kinds $34
 * and $36: +$32 bit 0 cleared), +$50 less 2, and self's position at +$4C,
 * +$AE (X) and +$A4, +$9C (Y). */
static void make_copy(uint32_t self, uint32_t copy, form_t form) {
    for (uint32_t i = 0u; i < 0x100u; i += 2u) sor2_w16(copy + i, sor2_r16(self + i));
    sor2_w16(copy + OBJ_STATE, 0x36u);
    set_anim(copy, BUSY_ANIM);
    set8(copy + OBJ_FLAGS_DE, 0x01u);
    if (form != FORM_PLAIN) clr8(copy + OBJ_FLAGS_32, 0x01u);
    sor2_w16(copy + OBJ_50, (uint16_t)(sor2_r16(copy + OBJ_50) - 2u));
    const uint16_t x = sor2_r16(self + OBJ_X);
    sor2_w16(copy + 0x4Cu, x);
    sor2_w16(copy + 0xAEu, x);
    const uint16_t y = sor2_r16(self + OBJ_Y);
    sor2_w16(copy + 0xA4u, y);
    sor2_w16(copy + 0x9Cu, y);
}

/* $01B22C (also $01B608, $01B998): call two copies of itself (enemy
 * objects from $00E3B4), the first pointing back at self (+$AA), the
 * second at the first; then move kind 1, animation $4A (kind $16: sound
 * $0231). With no free object, walk past ($01B028; for the second, with
 * D1.W $FFFF from the copy's loop). */
static void call_copies(uint32_t self, form_t form, const sor2_target_t *t) {
    const sor2_slot_t first = sor2_take_any_enemy_slot();
    if (!first.found) {
        walk_past(self, t->dy, t->dirs);
        return;
    }
    sor2_w16(self + OBJ_50, 0x28u);
    make_copy(self, first.obj, form);
    sor2_w32(first.obj + OBJ_ACCEL_X, self);
    const sor2_slot_t second = sor2_take_any_enemy_slot();
    if (!second.found) {
        walk_past(self, t->dy, 0xFFFFu);
        return;
    }
    make_copy(self, second.obj, form);
    sor2_w32(second.obj + OBJ_ACCEL_X, first.obj);
    sor2_enemy_move1(self);
    set_anim(self, BUSY_ANIM);
    if (form == FORM_PLAIN) sor2_sound_request(CALL_SOUND);
}

/* $01B05C, $01B07E (also $01B510, $01B532, $01B8EA, $01B90C): a target
 * in the air makes it call copies (kind $36: $01B974); else move kind
 * `move`, +$D0 drawn from +$FC. */
static void close_in(uint32_t self, form_t form, const sor2_target_t *t, uint16_t move);

/* $01B974: kind $36 by a target in the air: one in animation $30 or above
 * makes it call copies; else state $42, animation $46. */
static void pipe_up(uint32_t self, const sor2_target_t *t) {
    if (sor2_r16(t->target + OBJ_ANIM) >= 0x30u) {
        call_copies(self, FORM_PIPE, t);
        return;
    }
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, 0x42u);
    set_anim(self, 0x46u);
}

static void close_in(uint32_t self, form_t form, const sor2_target_t *t, uint16_t move) {
    if (sor2_r16(t->target + OBJ_Z) != 0u) {
        if (form == FORM_PIPE) {
            pipe_up(self, t);
        } else {
            call_copies(self, form, t);
        }
        return;
    }
    sor2_w16(self + OBJ_MOVE, move);
    sor2_w16(self + OBJ_MOVE_D0, draw_fc(self));
}

/* $01B0D8: grab the target (state $0C for it), pushing it $18 back at
 * the screen's edges, then $00552C. */
static void grab(uint32_t self, uint32_t target) {
    clr8(target + OBJ_FLAGS_49, 0x01u);
    if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) set8(target + OBJ_FLAGS_49, 0x01u);
    set8(self + OBJ_FLAGS_49, 0x20u);
    set8(target + OBJ_FLAGS_49, 0x10u);
    clr8(self + OBJ_FLAGS_49, 0x80u);
    clr8(target + OBJ_FLAGS_49, 0x80u);
    sor2_w32(self + OBJ_HOLDING, target);
    sor2_w32(self + OBJ_HELD_BY, 0u);
    sor2_w32(target + OBJ_HELD_BY, self);
    sor2_w32(target + OBJ_HOLDING, 0u);
    set_anim(target, 0x0Cu);
    sor2_w16(target + OBJ_STATE, 0x0Cu);
    const int16_t screen_x = (int16_t)(uint16_t)(sor2_r16(CAMERA_X) + sor2_r16(self + OBJ_X));
    if (screen_x <= 0x38) {
        clr8(self + OBJ_FACING, 0x01u);
        sor2_w16(target + OBJ_X, (uint16_t)(sor2_r16(target + OBJ_X) - 0x18u));
    } else if (screen_x >= 0x108) {
        set8(self + OBJ_FACING, 0x01u);
        sor2_w16(target + OBJ_X, (uint16_t)(sor2_r16(target + OBJ_X) + 0x18u));
    }
    const uint16_t face = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) ^ 1u);
    sor2_w16(target + OBJ_ANIM, (uint16_t)((sor2_r16(target + OBJ_ANIM) & 0xFFFEu) | face));
    sor2_w16(self + OBJ_MOVE_D0, 0x0Eu);
    sor2_w16(self + OBJ_MOVE, 0u);
    (void)sor2_hold_reaction(self);
}

/* $01B186, $01B1C6: on screen, at level `level` or above and by the odds
 * +$FE, take an item object ($010F6C) and go to `state` with animation
 * `anim`; else move kind 4 ($00F1B4), or with no item object walk past. */
static void take_item(uint32_t self, const sor2_target_t *t, uint8_t level, uint16_t state, uint16_t anim) {
    if (sor2_off_screen_x(self) || sor2_r8(self + OBJ_LEVEL) < level || !by_odds(self, 0xFEu)) {
        sor2_enemy_move4(self);
        return;
    }
    if (!sor2_take_item_slot().found) {
        walk_past(self, t->dy, t->dirs);
        return;
    }
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
}

/* $01AF5C: kind $16 decides anew. */
static void decide_plain(uint32_t self) {
    if (sor2_r16(self + OBJ_50) != 0u) {
        move1(self);
        return;
    }
    /* $01AF62: an item it can ride (a knife or a pipe) is picked up */
    const sor2_slot_t ride = sor2_find_ride(self);
    if (ride.found) {
        const uint16_t kind = sor2_r16(ride.obj + OBJ_KIND);
        if (kind == 0x44u || kind == 0x42u) {
            sor2_w16(self + OBJ_KIND, kind == 0x44u ? KIND_KNIFE : KIND_PIPE);
            sor2_enemy_pick_up_item(self, ride.obj);
            sor2_w16(self + OBJ_MOVE, 0u);
            sor2_w16(self + OBJ_MOVE_D0, 0u);
            sor2_w16(self + OBJ_STATE, 0x4Au);
            set_anim(self, 0x18u);
            return;
        }
    }
    /* $01AFAC */
    set_anim(self, 0x00u);
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        move1(self);
        return;
    }
    const uint8_t f = sor2_r8(t.target + OBJ_FLAGS_49);
    if (t.dist < 0x1Au) {
        /* $01B0A0: close to a target that can be hit, not held or
         * holding, on the ground: grab it by the odds +$FD, else move
         * kind 4 */
        if ((f & 0x80u) != 0u && (f & 0x30u) == 0u && sor2_r16(t.target + OBJ_Z) == 0u) {
            if (by_odds(self, 0xFDu)) {
                grab(self, t.target);
            } else {
                sor2_enemy_move4(self);
            }
            return;
        }
    } else if (t.dist > 0xB8u) {
        face_and_go(self, t.dirs);
        return;
    } else if (t.dy > 7u) {
        if (sor2_enemy_choose_move(self)) face_and_go(self, t.dirs);
        return;
    }
    /* $01AFF0 */
    if ((f & 0x80u) == 0u) {
        if (sor2_enemy_choose_move(self)) face_and_go(self, t.dirs);
        return;
    }
    if (t.dx < 0x2Eu) {
        close_in(self, FORM_PLAIN, &t, 9u);
    } else if (t.dx < 0x3Cu) {
        close_in(self, FORM_PLAIN, &t, 0x0Bu);
    } else if (t.dx < 0x96u) {
        if (sor2_r16(t.target + OBJ_Z) != 0u) {
            call_copies(self, FORM_PLAIN, &t);
            return;
        }
        take_item(self, &t, 3u, 0x34u, 0x38u);
    } else if (t.dx < 0xC8u) {
        take_item(self, &t, 4u, 0x20u, 0x34u);
    } else {
        walk_past(self, t.dy, t.dirs);
    }
}

/* $01B5E0 (and $01B940): a leap: +$2E, +$2A, +$AA, +$D0 and +$D4 as
 * given, move kind 0, state $3A and animation $1C. */
static void leap(uint32_t self, uint32_t z, uint32_t x, uint32_t accel, uint16_t count, uint16_t base) {
    sor2_w32(self + OBJ_SPEED_Z, z);
    sor2_w32(self + OBJ_SPEED_X, x);
    sor2_w32(self + OBJ_ACCEL_X, accel);
    sor2_w16(self + OBJ_MOVE_D0, count);
    sor2_w16(self + OBJ_MOVE_D4, base);
    sor2_w16(self + OBJ_MOVE, 0u);
}

/* $01B5E0's end: facing right the X speeds turn, then state $3A. */
static void leap_go(uint32_t self, bool turn) {
    if (turn && (sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
        sor2_w32(self + OBJ_SPEED_X, (uint32_t)-sor2_r32(self + OBJ_SPEED_X));
        sor2_w32(self + OBJ_ACCEL_X, (uint32_t)-sor2_r32(self + OBJ_ACCEL_X));
    }
    set_anim(self, 0x1Cu);
    sor2_w16(self + OBJ_STATE, 0x3Au);
}

/* $01B45A, $01B83C: kinds $34 and $36 decide anew. */
static void decide_held(uint32_t self, form_t form) {
    if (sor2_r16(self + OBJ_50) != 0u) {
        move1(self);
        return;
    }
    set_anim(self, 0x00u);
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (!t.found) {
        move1(self);
        return;
    }
    if (t.dist > 0xC0u) {
        sor2_enemy_move6(self);
        return;
    }
    if (t.dy > 7u || (sor2_r8(t.target + OBJ_FLAGS_49) & 0x80u) == 0u) {
        if (sor2_enemy_choose_move(self)) sor2_enemy_move3(self);
        return;
    }
    if (form == FORM_KNIFE) {
        if (t.dx < 0x3Cu) {
            close_in(self, form, &t, 9u);
        } else if (t.dx < 0x46u) {
            close_in(self, form, &t, 0x0Bu);
        } else if (t.dx < 0x96u) {
            /* $01B554 */
            if (!by_odds(self, 0xFFu)) {
                sor2_enemy_move4(self);
                return;
            }
            leap(self, 0xFFFC0000u, 0u, 0x5000u, (uint16_t)(sor2_random_below(0x14u) + 0x14u), 6u);
            leap_go(self, true);
        } else if (t.dx < 0xC8u) {
            /* $01B596 */
            if (sor2_r16(t.target + OBJ_Z) != 0u) {
                call_copies(self, form, &t);
                return;
            }
            if (!by_odds(self, 0xFFu)) {
                sor2_enemy_move4(self);
                return;
            }
            leap(self, 0xFFFB0000u, 0x00018000u, 0x4000u, (uint16_t)(sor2_random_below(0x1Eu) + 0x1Eu), 0x14u);
            leap_go(self, true);
        } else {
            walk_past(self, t.dy, t.dirs);
        }
        return;
    }
    if (t.dx < 0x2Eu) {
        close_in(self, form, &t, 0x0Bu);
    } else if (t.dx < 0x44u) {
        /* $01B92E */
        if (!by_odds(self, 0xFFu)) {
            sor2_enemy_move4(self);
            return;
        }
        leap(self, 0xFFFA0000u, 0u, 0u, 0x28u, 4u);
        leap_go(self, false);
    } else if (t.dx < 0x64u) {
        close_in(self, form, &t, 9u);
    } else {
        walk_past(self, t.dy, t.dirs);
    }
}

static void decide(uint32_t self, form_t form) {
    if (form == FORM_PLAIN) {
        decide_plain(self);
    } else {
        decide_held(self, form);
    }
}

/* Count +$D0 down; below zero move kind 0, `state`, animation `anim` and
 * (when nonzero) `sound`. */
static void finish_to(uint32_t self, uint16_t state, uint16_t anim, uint16_t sound) {
    if (!counted_out(self)) return;
    sor2_w16(self + OBJ_MOVE, 0u);
    sor2_w16(self + OBJ_MOVE_D0, 0u);
    sor2_w16(self + OBJ_STATE, state);
    set_anim(self, anim);
    if (sound != 0u) sor2_sound_request(sound);
}

/* $01B416, $01B7EA: kinds $34 and $36's move kinds 9 and $0A. */
static void finish_held(uint32_t self, form_t form) {
    if (form == FORM_KNIFE) {
        finish_to(self, 0x38u, 0x42u, 0u);
    } else {
        finish_to(self, 0x40u, 0x44u, SWING_SOUND);
    }
}

/* $01AD5E (also $01B2E0, $01B6B4): the move kind +$CE's code (the word
 * offsets at $01AD6C, $01B2EE, $01B6C2). */
static void by_move(uint32_t self, form_t form, sor2_target_t t) {
    for (;;) {
        switch (sor2_r16(self + OBJ_MOVE)) {
        case 0u:
            stand(self, form);
            return;
        case 1u:
            check(self, form, &t);
            return;
        case 2u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way8(self));
            check(self, form, &t);
            return;
        case 3u: {
            const sor2_stand_off_t so = sor2_enemy_stand_off(self, sor2_r16(self + OBJ_MOVE_D4));
            if (!so.found || (so.way & 0x8000u) != 0u) {
                stand(self, form);
                return;
            }
            sor2_w16(self + OBJ_MOVE_D2, so.way);
            check(self, form, &t);
            return;
        }
        case 4u:
            sor2_w16(self + OBJ_MOVE_D2, sor2_enemy_way16(self, (uint8_t)sor2_r16(self + OBJ_MOVE_D4)));
            if (form == FORM_PLAIN) {
                walk(self, form);
            } else {
                check(self, form, &t);
            }
            return;
        case 5u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) ^ 4u));
            walk(self, form);
            return;
        case 6u:
            sor2_w16(self + OBJ_MOVE_D2, (uint16_t)(sor2_enemy_way8(self) + sor2_r16(self + OBJ_MOVE_D4)));
            walk(self, form);
            return;
        case 7u:
            /* $01AD84: move kind 5, a new pick, and the new kind's code */
            sor2_enemy_move5(self);
            t = sor2_pick_target(self);
            continue;
        case 8u:
            walk(self, form);
            return;
        case 9u:
            if (form != FORM_PLAIN) {
                finish_held(self, form);
                return;
            }
            /* $01AEBC */
            if (!counted_out(self)) return;
            sor2_w16(self + OBJ_MOVE, (uint16_t)(sor2_r16(self + OBJ_MOVE) + 1u));
            sor2_w16(self + OBJ_MOVE_D0, draw_fc(self));
            sor2_w16(self + OBJ_STATE, 0x16u);
            set_anim(self, 0x3Au);
            sor2_sound_request(LEAP_SOUND);
            return;
        case 0x0Au:
            if (form != FORM_PLAIN) {
                finish_held(self, form);
                return;
            }
            /* $01AEFA */
            if (t.dy > 7u || t.dx >= 0x38u) {
                decide(self, form);
                return;
            }
            finish_to(self, 0x18u, 0x3Cu, LEAP_SOUND);
            return;
        case 0x0Bu:
            if (form == FORM_PIPE) {
                finish_to(self, 0x44u, 0x48u, 0u);
            } else {
                finish_to(self, 0x32u, 0x36u, 0u);
            }
            return;
        default:
            /* The original reads an offset past its twelve-entry table. */
            sor2_outside_slice(form == FORM_PLAIN ? 0x01AD6Au : form == FORM_KNIFE ? 0x01B2ECu : 0x01B6C0u);
            return;
        }
    }
}

/* $01ADC6: kind $16 with no target at all: +$D0 = 1 wanders ($00F088);
 * else move kind 0 stands, 1 walks, any other wanders. */
static void no_target_plain(uint32_t self) {
    if (sor2_r16(self + OBJ_MOVE_D0) != 1u) {
        const uint16_t move = sor2_r16(self + OBJ_MOVE);
        if (move == 0u) {
            stand(self, FORM_PLAIN);
            return;
        }
        if (move == 1u) {
            walk(self, FORM_PLAIN);
            return;
        }
    }
    sor2_enemy_wander(self);
}

/*
 * @routine $01AD20
 *
 * State 2 of kinds $16, $34 and $36 (table $01A976), fighting. Kinds $34
 * and $36 holding their item (+$32 bit 0) take their own forms ($01B2C4,
 * $01B698); any other becomes kind $16. Then the hit and held reactions
 * ($00541A, $00552C; either taken ends the frame). With a strict target
 * ($00F342) it faces it every eighth frame ($00F06A) and runs its move
 * kind +$CE (word offsets at $01AD6C, $01B2EE, $01B6C2): 0 stand, 1 walk
 * and check, 2 to 4 a way to the target ($00F496, $00F5B2 with base +$D4,
 * $00F520 with +$D4; kind $16's 4 then only walks), 5 and 6 a way from it
 * or turned by +$D4, 7 kind 5 ($00F1E8) and a new pick ($00F234), 8 walk,
 * 9 to $0B count down to a state (kind $16: 9 steps to $0A, state $16;
 * $0A, level and within $38, state $18; $0B state $32). Walking and
 * standing count +$D0 down and decide anew below zero: kind $16 picks up
 * a knife or pipe it can ride ($00F736, $00F7AC: kind $34 or $36, state
 * $4A), grabs a close target by the odds +$FD, closes in (move kinds 9,
 * $0B), takes an item object ($010F6C: states $34, $20) by its level and
 * the odds +$FE, calls two copies of itself ($00E3B4, state $36, sound
 * $0231) at a target in the air, walks past, or goes ($00F0E0, state
 * $2A); kinds $34 and $36 leap (state $3A) by the odds +$FF, close in or
 * call copies, or take move kinds 3, 4, 6 ($00F182, $00F1B4, $00F212).
 * Without a strict target it goes for any ($00F234: faces it, +$D0 2, a
 * way by $00F5B2 at distance $A0, or $80 holding), or with none stands
 * (kind $16: stands, walks or wanders, $00F088). The dispatcher reads no
 * register it leaves.
 */
void sor2_kind16_fight_state(uint32_t self) {
    form_t form = FORM_PLAIN;
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u) {
        const uint16_t kind = sor2_r16(self + OBJ_KIND);
        if (kind == KIND_KNIFE) form = FORM_KNIFE;
        if (kind == KIND_PIPE) form = FORM_PIPE;
    }
    if (form == FORM_PLAIN) sor2_w16(self + OBJ_KIND, KIND_PLAIN);
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const sor2_target_t t = sor2_pick_target_strict(self);
    if (t.found) {
        sor2_face_target_every8(self, t.dirs);
        by_move(self, form, t);
        return;
    }
    const sor2_target_t any = sor2_pick_target(self);
    if (!any.found) {
        if (form == FORM_PLAIN) {
            no_target_plain(self);
        } else {
            stand(self, form);
        }
        return;
    }
    sor2_face_target_every8(self, any.dirs);
    sor2_w16(self + OBJ_MOVE_D0, 2u);
    const sor2_stand_off_t so = sor2_enemy_stand_off(self, form == FORM_PLAIN ? STAND_OFF_16 : STAND_OFF_HELD);
    if (!so.found || (so.way & 0x8000u) != 0u) {
        stand(self, form);
        return;
    }
    sor2_w16(self + OBJ_MOVE_D2, so.way);
    sor2_w16(self + OBJ_MOVE_D6, 0x0Cu);
    walk(self, form);
}

/*
 * @inside $01C092 (its tail $01C0B8)
 *
 * $01C092's waking: +$DE bit 0 and +$0A bit 7 cleared, +$49 bit 7 set,
 * state $2C, animation $20, speeds +$2A and +$2E 0.
 */
static void wake(uint32_t self) {
    clr8(self + OBJ_FLAGS_DE, 0x01u);
    clr8(self + OBJ_FLAGS_0A, 0x80u);
    set8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    set_anim(self, 0x20u);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Z, 0u);
}

/* $01AC5E, $01AC96: kind $34 or $36 takes an item object ($010F6C) as its
 * item of kind `item` (graphics `tiles`, held at `height`, $01ACD8); with
 * none it becomes kind $16. */
static void take_own_item(uint32_t self, uint16_t item, uint16_t tiles, uint16_t height) {
    const sor2_slot_t s = sor2_take_item_slot();
    if (!s.found) {
        sor2_w16(self + OBJ_KIND, KIND_PLAIN);
        return;
    }
    sor2_w32(self + OBJ_LINKED, s.obj);
    set8(self + OBJ_FLAGS_32, 0x01u);
    sor2_w16(self + OBJ_HELD, item);
    sor2_w32(s.obj + OBJ_LINKED, self);
    sor2_w16(s.obj + OBJ_KIND, item);
    sor2_w16(s.obj + 0x0Au, tiles);
    sor2_kind22_hold_item(s.obj, self);
    sor2_w16(s.obj + OBJ_ITEM_Y, height);
}

/*
 * @routine $01AA0E
 *
 * State $14 of kinds $16, $34 and $36 (table $01A976): set up. The 32
 * bytes of its level's parameters (+$DF, at most $0A; the table at
 * $01AA84) go to +$E0. Kinds $34 and $36 take their item (a knife, kind
 * $44; a pipe, kind $42). Then the low four bits of the move kind +$CE
 * (cleared) choose how it starts: 1 waiting ($00E63E, state $46), 2 up
 * high (+$5E and +$06 less the high four bits << 15; state $48, then
 * $01C092), 3 higher still (+$5E $FF000000; state $4C, then awake at
 * once, $01C0B8), any other fighting (state 0, then $01AD20). It returns
 * the D3.B $00E63E or $01C092 leaves, else `d3` (waking writes none; the
 * fight leaves +$DE bit 4 clear, so the area move replaces it).
 */
uint8_t sor2_kind16_setup_state(uint32_t self, uint8_t d3) {
    uint8_t level = sor2_r8(self + OBJ_LEVEL);
    if (level > 0x0Au) level = 0x0Au;
    const uint8_t *params = sor2_data(PARAMS + (uint32_t)level * 0x20u, 0x20u);
    for (uint32_t i = 0u; i < 0x20u; i++) sor2_w8(self + OBJ_PARAMS + i, params[i]);
    const uint16_t kind = sor2_r16(self + OBJ_KIND);
    if (kind == KIND_KNIFE) {
        take_own_item(self, 0x44u, 0x0220u, 0x10u);
    } else if (kind == KIND_PIPE) {
        take_own_item(self, 0x42u, 0x022Eu, 0x20u);
    }
    /* $01AA44 */
    const uint16_t move = sor2_r16(self + OBJ_MOVE);
    sor2_w16(self + OBJ_MOVE, 0u);
    switch (move & 0x0Fu) {
    case 1u:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x46u);
        set_anim(self, 0x1Au);
        return sor2_enemy_wait_wake_d3(self, d3);
    case 2u: {
        const uint32_t drop = (uint32_t)-(((uint32_t)(move & 0xF0u) << 16) >> 1);
        sor2_w32(self + OBJ_Z, drop);
        sor2_w32(self + OBJ_Z_POS, sor2_r32(self + OBJ_Z_POS) + drop);
        clr8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x48u);
        set_anim(self, 0x4Cu);
        return sor2_kind16_lurk_state(self, d3);
    }
    case 3u:
        sor2_w32(self + OBJ_Z, 0xFF000000u);
        sor2_w32(self + OBJ_Z_POS, sor2_r32(self + OBJ_Z_POS) + 0xFF000000u);
        set8(self + OBJ_FLAGS_0A, 0x80u);
        sor2_w16(self + OBJ_STATE, 0x4Cu);
        set_anim(self, 0x4Cu);
        wake(self);
        return d3;
    default:
        clr8(self + OBJ_FLAGS_DE, 0x01u);
        sor2_w16(self + OBJ_STATE, 0x02u);
        set_anim(self, 0x00u);
        sor2_kind16_fight_state(self);
        return d3;
    }
}
