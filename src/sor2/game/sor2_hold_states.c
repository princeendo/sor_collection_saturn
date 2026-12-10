/*
 * The player's state handlers while holding an enemy or held by one
 * (M2.2b): the handlers that the dispatchers $00B44E and $00B4CC reach
 * through the per-kind state tables (states $0C, $0E, $16, $1A, $1C and
 * $30). Each takes the object in A2; those that read the buttons take
 * D7.W, and those that end in the hit test $004CBE take the dispatcher's
 * D3.B for it. The dispatchers read no register or flag they leave.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the character, 0-6 in twos */
    OBJ_SCREEN_X = 0x02u,   /* word: the screen X */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: the facing */
    OBJ_FRAME_16 = 0x16u,   /* word: the animation's frame */
    OBJ_FRAME_18 = 0x18u,   /* word */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_POS_X = 0x20u,      /* long: X (16.16) */
    OBJ_SPEED_2A = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long */
    OBJ_3A = 0x3Au,         /* word: the hold's countdown */
    OBJ_X_40 = 0x40u,       /* word */
    OBJ_FLAGS_48 = 0x48u,   /* bit 7: being thrown */
    OBJ_FLAGS_49 = 0x49u,   /* bit 4 held, 5 holding, 7 */
    OBJ_FREEZE = 0x4Au,     /* byte */
    OBJ_4B = 0x4Bu,         /* byte: the buttons' high byte */
    OBJ_53 = 0x53u,         /* byte; bit 0 */
    OBJ_5A = 0x5Au,         /* long */
    OBJ_HEIGHT = 0x5Eu,     /* word */
    OBJ_72 = 0x72u,         /* word: the knee count, 0-6 in twos */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_HOLDING = 0x86u,    /* long: the object held */
    OBJ_HELD_BY = 0x8Au,    /* long: the object holding it */
    OBJ_9B = 0x9Bu,         /* byte */
    HELD_ANIMS = 0x00C7D4u,  /* words by the holder's kind: thrown facing it */
    BEHIND_ANIMS = 0x00C89Au, /* words by the holder's kind: thrown from behind */
    TOWARD_BITS = 0x00CA24u, /* bytes by the facing: the button bit toward it */
    KNEE_ANIMS = 0x00CB52u,  /* words by +$72 */
    THROW_SOUNDS = 0x00CDAAu, /* words by kind */
    JUMP_SPEED_Y = 0x00AE86u, /* longs by kind */
    SOUND_KIND6 = 0x022Bu,
    SOUND_TURN_THROW = 0x022Cu,
    TOUCH_FIRST = 0xFFFFF700u, /* $004B18's six objects, $80 apart */
    TOUCH_PAST = 0xFFFFFA00u,
    HOLD_X_FRONT = 0x00561Au,  /* words by facing + kind: X from the held object */
    HOLD_X_BEHIND = 0x005692u,
    KIND_20 = 0x20u,
    /* buttons (D7.W) */
    BTN_10 = 0x0010u,
    BTN_20 = 0x0020u,
    BTN_40 = 0x0040u,
    BTN_LEFT = 0x0400u,
    BTN_RIGHT = 0x0800u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static uint16_t facing(uint32_t obj) { return (uint16_t)(sor2_r16(obj + OBJ_ANIM) & 1u); }
static void set_anim(uint32_t obj, uint16_t bits) { sor2_w16(obj + OBJ_ANIM, (uint16_t)(facing(obj) | bits)); }
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }
static uint16_t kind(uint32_t obj) { return sor2_r16(obj + OBJ_KIND); }

/* A word (byte) of the holder at +$8A. +$8A can be 0 when the throw comes (2p-ab-brawl
 * tick 98,421); the 68000 then reads the cartridge's vector table ($00000C:
 * kind 0), which the work RAM accessors do not reach. */
static uint16_t holder16(uint32_t self, uint32_t offset) {
    const uint32_t at = (sor2_r32(self + OBJ_HELD_BY) + offset) & 0xFFFFFFu;
    return at < 0xFF0000u ? sor2_be16(sor2_data(at, 2u)) : sor2_r16(at);
}
static uint8_t holder8(uint32_t self, uint32_t offset) {
    const uint32_t at = (sor2_r32(self + OBJ_HELD_BY) + offset) & 0xFFFFFFu;
    return at < 0xFF0000u ? *sor2_data(at, 1u) : sor2_r8(at);
}

/* The held object +$86 can be 0 when the hold ends (Stage 8 from the
 * start-stage option, tick 2,914): the 68000 then reads the cartridge's
 * vector table ($000049 = 0: not held) and its writes there do nothing,
 * which the work RAM accessors would put at $FF0049. */
static uint8_t held8(uint32_t obj, uint32_t offset) {
    const uint32_t at = (obj + offset) & 0xFFFFFFu;
    return at < 0xFF0000u ? *sor2_data(at, 1u) : sor2_r8(at);
}
static uint16_t held16(uint32_t obj, uint32_t offset) {
    const uint32_t at = (obj + offset) & 0xFFFFFFu;
    return at < 0xFF0000u ? sor2_be16(sor2_data(at, 2u)) : sor2_r16(at);
}
static void held_or8(uint32_t obj, uint32_t offset, uint8_t bits, bool set) {
    const uint32_t at = (obj + offset) & 0xFFFFFFu;
    if (at < 0xFF0000u) return; /* a cartridge write */
    sor2_w8(at, set ? (uint8_t)(sor2_r8(at) | bits) : (uint8_t)(sor2_r8(at) & ~bits));
}

/* A word of a table by a byte offset (the original's d(PC,Dn.W)). */
static uint16_t table16(uint32_t table, uint16_t offset) {
    return sor2_be16(sor2_data(table + (uint32_t)(int32_t)(int16_t)offset, 2u));
}

/* Is the button toward the facing pressed (BTST with the bit at $CA24)? */
static bool toward(uint32_t self, uint16_t buttons) {
    const uint8_t bit = *sor2_data(TOWARD_BITS + facing(self), 1u);
    return ((uint32_t)buttons & (1u << (bit & 31u))) != 0u;
}

/* +$3A less 1: true at 0 (the hold ends). */
static bool count_down(uint32_t self) {
    const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_3A) - 1u);
    sor2_w16(self + OBJ_3A, n);
    return n == 0u;
}

/* $00541A's first instruction, `move.b $49(a2),d6`: the D6.B it leaves
 * (dead after the state handlers, but the walk-off saves it). */
static void hit_reaction_d6(uint32_t self, uint16_t *d6) {
    *d6 = (uint16_t)((*d6 & 0xFF00u) | sor2_r8(self + OBJ_FLAGS_49));
}

/* Held by +$8A and not thrown: any of the low seven buttons counts the
 * hold down (not for a holder of kind $20, whose test leaves D7.W
 * unmasked; the others leave D7.W & $7F), and it gets free when the
 * count ends or the holder lets go (bit 5 of its +$49); else the hit
 * reaction ($00541A, whose result changes nothing here). */
static void held(uint32_t self, uint16_t *d6, uint16_t *d7) {
    if (holder16(self, OBJ_KIND) != KIND_20) {
        *d7 &= 0x7Fu;
        if (*d7 != 0u && count_down(self)) {
            sor2_leap_done(self);
            return;
        }
    }
    if ((holder8(self, OBJ_FLAGS_49) & 0x20u) == 0u) {
        sor2_leap_done(self);
        return;
    }
    hit_reaction_d6(self, d6);
    (void)sor2_hit_reaction(self);
}

/* The thrown start common to $00C77C and $00C86C: state, hit-stop 0, the
 * linked object knocked off; returns the holder's kind. */
static uint16_t start_thrown(uint32_t self, uint16_t state) {
    sor2_w16(self + OBJ_STATE, state);
    sor2_w8(self + OBJ_FREEZE, 0u);
    sor2_knock_off_linked(self);
    return holder16(self, OBJ_KIND);
}

/*
 * @routine $00C77C
 *
 * State $0C: `self` (A2) held by +$8A, facing it, with its buttons (D7.W).
 * Thrown (+$48 bit 7): state $10 ($00D132), +$4A = 0, $011BA2, and the
 * animation $2A for a kind 4 holder in animation $4E or above, $2C for
 * kind 0 in $50 or above, else the word at HELD_ANIMS + its kind.
 * Otherwise as held(). D6.W and D7.W (`d6`, `d7`: in, the buttons; out)
 * are what it leaves, which only the walk-off's fade saves ($008812).
 */
void sor2_held_facing_state(uint32_t self, uint16_t *d6, uint16_t *d7) {
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        held(self, d6, d7);
        return;
    }
    const uint16_t k = start_thrown(self, 0x10u);
    const uint16_t holder_anim = holder16(self, OBJ_ANIM);
    uint16_t anim;
    if (k == 4u && holder_anim >= 0x4Eu) {
        anim = 0x2Au;
    } else if (k == 0u && holder_anim >= 0x50u) {
        anim = 0x2Cu;
    } else {
        anim = table16(HELD_ANIMS, k);
    }
    set_anim(self, anim);
}

/*
 * @routine $00C86C
 *
 * State $0E: held from behind. As $00C77C, but thrown it takes state $12
 * ($00D356) and the word at BEHIND_ANIMS + the holder's kind. `d6` and
 * `d7` as $00C77C's.
 */
void sor2_held_behind_state(uint32_t self, uint16_t *d6, uint16_t *d7) {
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        held(self, d6, d7);
        return;
    }
    set_anim(self, table16(BEHIND_ANIMS, start_thrown(self, 0x12u)));
}

/* Let go of the held enemy and stand: +$49 bit 5 cleared, +$72 = 0,
 * state 2 with the facing kept. */
static void let_go(uint32_t self) {
    clear8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_72, 0u);
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/*
 * @routine $00C58E
 *
 * State $16: `self` (A2) knees the enemy it holds. The hit reaction
 * ($00541A) first; until the animation's last frame, the hit test
 * ($004CBE, with the dispatcher's D3.B `d3`). At the end, it lets go
 * when the held enemy +$86 is in state 6 or the knee count +$72 (+ 2)
 * reaches 6; else holds again (animation | 8, state $1A). Its callers
 * ($00B47A, $00B516) read no register it leaves.
 */
void sor2_knee_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (!last_frame(self)) {
        sor2_hit_test(self, d3);
        return;
    }
    if (held16(sor2_r32(self + OBJ_HOLDING), OBJ_STATE) != 6u) {
        const uint16_t n = (uint16_t)(sor2_r16(self + OBJ_72) + 2u);
        sor2_w16(self + OBJ_72, n);
        if (n != 6u) {
            set_anim(self, 8u);
            sor2_w16(self + OBJ_STATE, 0x1Au);
            return;
        }
    }
    let_go(self);
}

/*
 * @routine $00C5E6
 *
 * State $30 (and $1E, $2A for some kinds): a hold's last blow. Until the
 * animation's last frame, the hit reaction ($00541A) and then the hit
 * test ($004CBE, with the dispatcher's D3.B `d3`); at the end, the
 * height's word +$5E = 0, +$49 bit 7 set, and it lets go. Its callers
 * ($00B47A, $00B516) read no register it leaves.
 */
void sor2_hold_blow_state(uint32_t self, uint8_t d3) {
    if (!last_frame(self)) {
        if (sor2_hit_reaction(self)) return;
        sor2_hit_test(self, d3);
        return;
    }
    sor2_w16(self + OBJ_HEIGHT, 0u);
    or8(self + OBJ_FLAGS_49, 0x80u);
    let_go(self);
}

/* The throw over (state $1E, $00C900 and kin): its sound by kind, the
 * held enemy +$86 thrown (+$48 bit 7) and both +$49 bits 7, self's bit 5
 * cleared. */
static void throw_over(uint32_t self, uint32_t enemy) {
    sor2_sound_request(table16(THROW_SOUNDS, kind(self)));
    sor2_w16(self + OBJ_STATE, 0x1Eu);
    clear8(enemy + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x80u);
    or8(enemy + OBJ_FLAGS_48, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x20u);
}

/* Button $40 with health above 8: a jump off the held enemy (state $24),
 * which is let go (its +$49 bit 4). */
static void jump_off(uint32_t self, uint32_t enemy) {
    set_anim(self, 0x46u);
    sor2_w16(self + OBJ_STATE, 0x24u);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);
    clear8(self + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x20u);
    clear8(enemy + OBJ_FLAGS_49, 0x10u);
}

/* Button $20: the blow of state $22. Kind 0 keeps the buttons' high byte
 * at +$4B and jumps (+$3A = 4, Y speed $FFFC0000, +$2A = 0); the others
 * keep the X distance to the enemy at +$5A and rise to height $FFC0.
 * Returns true for kind 0. */
static bool blow_22(uint32_t self, uint32_t enemy, uint16_t buttons) {
    set_anim(self, 6u);
    sor2_w16(self + OBJ_STATE, 0x22u);
    clear8(enemy + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_49, 0x80u);
    if (kind(self) == 0u) {
        sor2_w8(self + OBJ_4B, (uint8_t)(buttons >> 8));
        sor2_w16(self + OBJ_3A, 4u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFC0000u);
        sor2_w32(self + OBJ_SPEED_2A, 0u);
        return true;
    }
    sor2_w32(self + OBJ_5A, sor2_r32(enemy + OBJ_POS_X) - sor2_r32(self + OBJ_POS_X));
    sor2_w16(self + OBJ_HEIGHT, 0xFFC0u);
    return false;
}

/* Knee (state $16) with the animation at KNEE_ANIMS + +$72. */
static void knee(uint32_t self) {
    set_anim(self, table16(KNEE_ANIMS, sor2_r16(self + OBJ_72)));
    sor2_w16(self + OBJ_STATE, 0x16u);
}

/* One knee only: +$72 = 4, animation $4E, state $16. */
static void last_knee(uint32_t self) {
    sor2_w16(self + OBJ_72, 4u);
    set_anim(self, 0x4Eu);
    sor2_w16(self + OBJ_STATE, 0x16u);
}

/* Buttons $20 and $40 while holding face to face ($00CB58). */
static void front_other_buttons(uint32_t self, uint32_t enemy, uint16_t buttons) {
    if ((buttons & BTN_20) != 0u) {
        if (blow_22(self, enemy, buttons)) {
            const uint16_t x = sor2_r16(enemy + OBJ_X_40);
            sor2_w16(enemy + OBJ_X_40, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x - 8u)
                                                                               : (uint16_t)(x + 8u));
        }
        return;
    }
    if (sor2_r16(self + OBJ_HEALTH) <= 8u || (buttons & BTN_40) == 0u) return;
    if ((buttons & BTN_LEFT) != 0u) {
        sor2_w16(self + OBJ_ANIM, 0u);
    } else if ((buttons & BTN_RIGHT) != 0u) {
        sor2_w16(self + OBJ_ANIM, 1u);
    } else {
        jump_off(self, enemy);
        return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) | 0x4Au));
    sor2_w16(self + OBJ_STATE, 0x28u);
    sor2_w32(self + OBJ_SPEED_Y, sor2_be32(sor2_data(JUMP_SPEED_Y + (uint32_t)(int32_t)(int16_t)(kind(self) * 2u), 4u)));
    clear8(self + OBJ_FLAGS_49, 0x20u);
    clear8(enemy + OBJ_FLAGS_49, 0x10u);
}

/*
 * @routine $00CA26
 *
 * State $1A: `self` (A2) holds the enemy +$86 face to face, with its
 * buttons (D7.W). It stands ($00C836) when the enemy is no longer held
 * (its +$49 bit 4); the hit reaction ($00541A) next. With left or right:
 * away from the facing (TOWARD_BITS), +$3A = $14 and button $10 knees
 * (KNEE_ANIMS); toward it, the hold counts down +$3A (0: stand), and
 * button $10 throws (animation $30, throw_over; kind 6: sound $022B and
 * one knee). Neither: button $10 throws for kind 4 (animation $4E, Y
 * speed $FFFD0000), leaps for kind 0 (animation $4E, state $2A, +$9B bit
 * 0), knees for kind 6 and gives one knee for the others. Without
 * button $10, buttons $20 and $40 (front_other_buttons). Its callers
 * ($00B47A, $00B516) read no register it leaves.
 */
void sor2_hold_front_state(uint32_t self, uint16_t buttons) {
    const uint32_t enemy = sor2_r32(self + OBJ_HOLDING);
    if ((held8(enemy, OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_leap_done(self);
        return;
    }
    if (sor2_hit_reaction(self)) return;
    if ((buttons & (BTN_LEFT | BTN_RIGHT)) != 0u) {
        if (!toward(self, buttons)) {
            sor2_w16(self + OBJ_3A, 0x14u);
            if ((buttons & BTN_10) != 0u) {
                knee(self);
            } else {
                front_other_buttons(self, enemy, buttons);
            }
            return;
        }
        if (count_down(self)) {
            sor2_leap_done(self);
            return;
        }
        if ((buttons & BTN_10) == 0u) {
            front_other_buttons(self, enemy, buttons);
        } else if (kind(self) == 6u) {
            sor2_sound_request(SOUND_KIND6);
            last_knee(self);
        } else {
            set_anim(self, 0x30u);
            throw_over(self, enemy);
        }
        return;
    }
    if ((buttons & BTN_10) == 0u) {
        front_other_buttons(self, enemy, buttons);
        return;
    }
    switch (kind(self)) {
    case 4u:
        set_anim(self, 0x4Eu);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);
        throw_over(self, enemy);
        break;
    case 0u:
        set_anim(self, 0x4Eu);
        sor2_w16(self + OBJ_STATE, 0x2Au);
        or8(self + OBJ_9B, 0x01u);
        break;
    case 6u:
        knee(self);
        break;
    default:
        last_knee(self);
        break;
    }
}

/*
 * @routine $00CC48
 *
 * State $1C: `self` (A2) holds the enemy +$86 from behind, with its
 * buttons (D7.W). It stands ($00C836) when the enemy is no longer held;
 * the hit reaction ($00541A) next. Button $40 with health above 8 jumps
 * off; button $20 is the blow of state $22 (the enemy's animation
 * becomes $0C for kinds other than 0). Otherwise the hold counts down
 * +$3A while the button toward the facing is held (0: stand), else +$3A
 * = $14; then button $10 throws back (state $20, animation $32, the sound
 * by kind): kind 6 sets +$9B bit 0, moves X +$40 by -$18 (+$18 when
 * +$0F bit 0 is set) and rises to height $FFD8; the others throw the
 * enemy (Y speed $FFFD0000, its +$48 bit 7, both +$49 bits 7, self's bit
 * 5 cleared). It leaves D6.B as the hit reaction does (`d6`); only the
 * walk-off's fade saves it ($008812).
 */
void sor2_hold_behind_state(uint32_t self, uint16_t buttons, uint16_t *d6) {
    const uint32_t enemy = sor2_r32(self + OBJ_HOLDING);
    if ((held8(enemy, OBJ_FLAGS_49) & 0x10u) == 0u) {
        sor2_leap_done(self);
        return;
    }
    hit_reaction_d6(self, d6);
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_HEALTH) > 8u && (buttons & BTN_40) != 0u) {
        jump_off(self, enemy);
        return;
    }
    if ((buttons & BTN_20) != 0u) {
        if (!blow_22(self, enemy, buttons)) set_anim(enemy, 0x0Cu);
        return;
    }
    if (toward(self, buttons)) {
        if (count_down(self)) {
            sor2_leap_done(self);
            return;
        }
    } else {
        sor2_w16(self + OBJ_3A, 0x14u);
    }
    if ((buttons & BTN_10) == 0u) return;
    if (kind(self) == 6u) {
        or8(self + OBJ_9B, 0x01u);
        const uint16_t x = sor2_r16(self + OBJ_X_40);
        sor2_w16(self + OBJ_X_40, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x + 0x18u)
                                                                          : (uint16_t)(x - 0x18u));
        sor2_w16(self + OBJ_HEIGHT, 0xFFD8u);
    } else {
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);
        or8(enemy + OBJ_FLAGS_48, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x20u);
        clear8(enemy + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x80u);
    }
    sor2_sound_request(table16(THROW_SOUNDS, kind(self)));
    set_anim(self, 0x32u);
    sor2_w16(self + OBJ_STATE, 0x20u);
}

/* The held object `enemy` set face to face with self (state $0C,
 * animation | $0C) or, facing the same way, from behind (state $0E,
 * animation | $0E); returns the X offset table for it: $00561A face to
 * face, $005692 from behind. */
static uint32_t held_pose(uint32_t self, uint32_t enemy) {
    if (((facing(self) ^ facing(enemy)) & 1u) == 0u) {
        set_anim(enemy, 0x0Eu);
        sor2_w16(enemy + OBJ_STATE, 0x0Eu);
        return HOLD_X_BEHIND;
    }
    set_anim(enemy, 0x0Cu);
    sor2_w16(enemy + OBJ_STATE, 0x0Cu);
    return HOLD_X_FRONT;
}

/* The word of `table` for self's kind and the facing bit `face`: the X
 * offset from the held object. */
static uint16_t hold_x(uint32_t self, uint32_t table, uint16_t face) {
    return table16(table, (uint16_t)((uint16_t)(face + kind(self)) * 2u));
}

/*
 * @routine $00CF68
 *
 * State $2C: `self` (A2) turns round with the object it holds (+$86),
 * with its buttons (D7.W). Both +$49 bits 7 cleared. At the animation's
 * end: both bits 7 set again, +$5A and the height cleared, the animation
 * $08 with the facing flipped, state $1A, +$72 = 0, +$3A = $14; facing
 * the way the held object faces, the animation and state move on by 2
 * (holding from behind, $1C) and the held object is held from behind,
 * else face to face (held_pose); X +$20 becomes the held object's plus
 * the offset for self's new facing and kind. If bit 0 of +$53 was set
 * already, it stands ($00C836). Before the end nothing more unless +$18
 * is 3; then kind 6 with button $10 throws: +$5A = 0, sound $022C, animation $52, state
 * $2A, both +$49 bits 7 and self's bit 5 cleared, the held object's +$48
 * bit 7 set, held_pose, and X +$20 from the held object's with the
 * flipped facing. Otherwise, with +$16 = 1, and the screen X +$02
 * set for a moment to the held object's plus the flipped-facing offset
 * (the pose's table, without changing the pose), touching an object
 * ($004B18) flips self's facing, and not touching one flips bit 0 of +$49
 * of the A3 that $004B18 leaves: $FFFA00, just past the six objects it
 * scans (the held object only for self at or above $FFF700, which skips
 * the scan). Its callers ($00B47A, $00B516) read no register it
 * leaves.
 */
void sor2_hold_turn_state(uint32_t self, uint16_t buttons) {
    const uint32_t enemy = sor2_r32(self + OBJ_HOLDING);
    clear8(self + OBJ_FLAGS_49, 0x80u);
    /* shortcut: only these +$49 writes allow an empty +$86; the position
     * reads and writes below do not, until a route shows one. */
    held_or8(enemy, OBJ_FLAGS_49, 0x80u, false);
    if (last_frame(self)) {
        or8(self + OBJ_FLAGS_49, 0x80u);
        held_or8(enemy, OBJ_FLAGS_49, 0x80u, true);
        sor2_w32(self + OBJ_5A, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        set_anim(self, 0x08u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
        sor2_w16(self + OBJ_STATE, 0x1Au);
        sor2_w16(self + OBJ_72, 0u);
        sor2_w16(self + OBJ_3A, 0x14u);
        const uint16_t face = facing(self);
        if (((face ^ facing(enemy)) & 1u) == 0u) {
            sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + 2u));
            sor2_w16(self + OBJ_STATE, (uint16_t)(sor2_r16(self + OBJ_STATE) + 2u));
        }
        const uint32_t table = held_pose(self, enemy);
        sor2_w16(self + OBJ_POS_X, (uint16_t)(sor2_r16(enemy + OBJ_POS_X) + hold_x(self, table, face)));
        const uint8_t f53 = sor2_r8(self + OBJ_53);
        sor2_w8(self + OBJ_53, (uint8_t)(f53 | 0x01u));
        if ((f53 & 0x01u) != 0u) sor2_leap_done(self);
        return;
    }
    if (sor2_r16(self + OBJ_FRAME_18) != 3u) return;
    if (kind(self) == 6u && (buttons & BTN_10) != 0u) {
        sor2_w32(self + OBJ_5A, 0u);
        sor2_sound_request(SOUND_TURN_THROW);
        set_anim(self, 0x52u);
        sor2_w16(self + OBJ_STATE, 0x2Au);
        clear8(enemy + OBJ_FLAGS_49, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x80u);
        or8(enemy + OBJ_FLAGS_48, 0x80u);
        clear8(self + OBJ_FLAGS_49, 0x20u);
        const uint16_t face = facing(self);
        const uint32_t table = held_pose(self, enemy);
        sor2_w16(self + OBJ_POS_X, (uint16_t)(sor2_r16(enemy + OBJ_POS_X) + hold_x(self, table, face ^ 1u)));
        return;
    }
    if (sor2_r16(self + OBJ_FRAME_16) != 1u) return;
    const uint16_t keep = sor2_r16(self + OBJ_SCREEN_X);
    const uint16_t face = facing(self);
    const uint32_t table = ((face ^ facing(enemy)) & 1u) != 0u ? HOLD_X_BEHIND : HOLD_X_FRONT;
    sor2_w16(self + OBJ_SCREEN_X, (uint16_t)(sor2_r16(enemy + OBJ_SCREEN_X) + hold_x(self, table, face ^ 1u)));
    if (sor2_find_touching(self) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) ^ 1u));
    } else {
        /* $004B18's A3 when it finds nothing: past its six objects
         * ($FFFA00) after the scan, or still the held object when self is
         * at or above $FFF700 (no scan). */
        const uint32_t a3 = self < TOUCH_FIRST ? TOUCH_PAST : enemy;
        sor2_w8(a3 + OBJ_FLAGS_49, (uint8_t)(sor2_r8(a3 + OBJ_FLAGS_49) ^ 0x01u));
    }
    sor2_w16(self + OBJ_SCREEN_X, keep);
}
