/*
 * The player's state handler while standing or walking ($00BD06), with the
 * hit and hold reactions that it and the other state handlers start with
 * ($00541A, $00552C) (M2.2b).
 *
 * $00541A, $00552C, and $00ADB0 and $00ADC0 (the special from the ground: A pressed)
 * end their taken paths with ADDQ.W #4,A7; RTS: they drop their caller's
 * return address and return to the caller's caller. The C returns true
 * there, and the caller must return at once. Replays cannot stop at such
 * a return, so they have no spec and no @routine tag of their own: host
 * parity checks them through $00BD06 (tests/parity/sor2/00BD06.c), whose
 * mutants are in this file. Their other callers are later work.
 */
#include "sor2_game.h"

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the character, 0-6 in twos */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0: faces left */
    OBJ_FACING = 0x0Fu,     /* bit 0 */
    OBJ_Y = 0x24u,          /* word */
    OBJ_SPEED_2A = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,    /* long */
    OBJ_FLAGS_32 = 0x32u,   /* bit 0: carrying a weapon */
    OBJ_LINKED = 0x34u,     /* long: the weapon carried */
    OBJ_WEAPON = 0x38u,     /* word: its kind */
    OBJ_3A = 0x3Au,         /* word */
    OBJ_SPEED_X = 0x40u,    /* long */
    OBJ_SPEED_DEPTH = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 4: holding a grabbed enemy; 2; 0 */
    OBJ_FLAGS_49 = 0x49u,   /* bit 2: hit; 4: held; 5: holding; 6, 7 */
    OBJ_4B = 0x4Bu,         /* byte */
    OBJ_50 = 0x50u,         /* word */
    OBJ_52 = 0x52u,         /* byte */
    OBJ_59 = 0x59u,         /* byte: nonzero, a taunt */
    OBJ_HEIGHT = 0x5Eu,     /* word */
    OBJ_HALF_DEPTH = 0x6Au, /* word */
    OBJ_HEALTH = 0x80u,     /* word */
    OBJ_COMBO = 0x9Cu,      /* word */
    OBJ_TIMER = 0x9Eu,      /* byte */
    OBJ_9F = 0x9Fu,         /* byte */
    OBJ_AE = 0xAEu,         /* word */
    OBJ_10 = 0x10u,         /* word */
    OBJ_LINK = 0x1Fu,       /* byte: a slot chain when above 0 ($00570A) */
    OBJ_X = 0x20u,          /* word */
    OBJ_53 = 0x53u,         /* byte */
    OBJ_72 = 0x72u,         /* word */
    OBJ_LIVES = 0x82u,      /* word */
    OBJ_HOLDING = 0x86u,    /* long: the object held */
    OBJ_HELD_BY = 0x8Au,    /* long: the object holding it, or the hitter */
    OBJ_DAMAGE = 0x8Eu,     /* word: the hit's damage */
    OBJ_BAR_CELLS = 0x90u,  /* word */
    OBJ_92 = 0x92u,         /* word */
    OBJ_9B = 0x9Bu,         /* byte */
    THROW_X_FACING = 0x00561Au, /* words by (facing + kind) * 2: X offsets */
    THROW_X_AWAY = 0x005692u,
    SPECIAL_SPEED_Y = 0x00BDF4u, /* longs by kind */
    COMBO_ANIMS = 0x00BFF4u,     /* words by +$9C */
    WALK_SPEEDS = 0x00C0EAu,     /* words by kind */
    JUMP_SOUNDS = 0x00AE0Eu,     /* words by kind */
    JUMP_SPEED_Y = 0x00AE86u,    /* longs by kind */
    GRAB_FIRST = 0xFFFFEF00u,    /* $0052B4's eight objects, $100 apart */
    GRAB_COUNT = 8u,
    GRAB_SIZE = 0x100u,
    /* buttons (D7.W) */
    BTN_DOWN = 0x0100u,
    BTN_UP = 0x0200u,
    BTN_LEFT = 0x0400u,
    BTN_RIGHT = 0x0800u,
};

static void clear_bit8(uint32_t addr, uint8_t bit) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bit)); }

static uint16_t anim_with(uint32_t obj, uint16_t bits) {
    return (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits);
}

/* The original's TST.B +$1F; BLE; BSR $00570A. */
static void free_chain_if_any(uint32_t self) {
    if ((int8_t)sor2_r8(self + OBJ_LINK) > 0) sor2_free_slot_chain(self);
}

/*
 * @inside $00541A (no @routine tag; see the top of this file)
 *
 * When bit 2 of +$49 (hit) of `self` (A2) is set, start its reaction and
 * return true (the original returns past its caller). With f = +$49 at
 * entry: free its slot chain ($00570A) when +$1F > 0; +$48 &= 1; clear
 * bits 2 and 5 of +$49; +$10 = $FFFF; the animation starts as f & 1.
 * Bit 0 of +$48 set: done. Otherwise, with A3 = +$8A (the hitter), take
 * the damage +$8E off the health +$80. Above 0 (signed), or at 0 or
 * below for a kind +$0C above 6 with lives +$82 left (a life is spent:
 * +$82 - 1, health + $68, +$90 = $0C): bit 6 of f set is a knock-down
 * (state $0A, animation | $14, +$49 bits 4 (with A3's bit 5, when f has
 * bit 4), 6 and 7 cleared, +$48 = 0, +$92 = 2, Y speed $FFFAC400,
 * $011BA2); else animation | $10, + 2 when bit 4 of +$49 is clear or
 * A3's +$0C is 0 with bit 0 of its +$9B set, and state 4. Otherwise it
 * falls (+$49 = 0, +$92 = 3, Y speed $FFFAC400, animation | $14, state
 * 6, $011BA2). With bit 2 clear it returns false
 * at once. Its caller $00BD06 reads no register it leaves (D1, D6.B,
 * A3).
 */
bool sor2_hit_reaction(uint32_t self) {
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    if ((f & 0x04u) == 0u) return false;
    free_chain_if_any(self);
    sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(sor2_r8(self + OBJ_FLAGS_48) & 0x01u));
    clear_bit8(self + OBJ_FLAGS_49, 0x04u);
    clear_bit8(self + OBJ_FLAGS_49, 0x20u);
    sor2_w16(self + OBJ_10, 0xFFFFu);
    uint16_t anim = (uint16_t)(f & 0x01u);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x01u) != 0u) return true;
    const uint32_t hitter = sor2_r32(self + OBJ_HELD_BY);
    const uint16_t damage = sor2_r16(self + OBJ_DAMAGE);
    const uint16_t health = sor2_r16(self + OBJ_HEALTH);
    sor2_w16(self + OBJ_HEALTH, (uint16_t)(health - damage));
    /* SUB.W; BLE: the signed difference at most 0. */
    if ((int32_t)(int16_t)health - (int32_t)(int16_t)damage <= 0) {
        if (sor2_r16(self + OBJ_KIND) <= 6u || sor2_r16(self + OBJ_LIVES) == 0u) {
            sor2_w8(self + OBJ_FLAGS_49, 0u);
            sor2_w16(self + OBJ_92, 3u);
            sor2_w32(self + OBJ_SPEED_Y, 0xFFFAC400u);
            sor2_w16(self + OBJ_ANIM, (uint16_t)(anim | 0x14u));
            sor2_w16(self + OBJ_STATE, 6u);
            sor2_knock_off_linked(self);
            return true;
        }
        sor2_w16(self + OBJ_LIVES, (uint16_t)(sor2_r16(self + OBJ_LIVES) - 1u));
        sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) + 0x68u));
        sor2_w16(self + OBJ_BAR_CELLS, 0x0Cu);
    }
    if ((f & 0x40u) == 0u) {
        anim |= 0x10u;
        const bool by_kind0 = sor2_r16(hitter + OBJ_KIND) == 0u && (sor2_r8(hitter + OBJ_9B) & 0x01u) != 0u;
        if (by_kind0 || (sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) anim = (uint16_t)(anim + 2u);
        sor2_w16(self + OBJ_ANIM, anim);
        sor2_w16(self + OBJ_STATE, 4u);
        return true;
    }
    if ((f & 0x10u) != 0u) {
        clear_bit8(self + OBJ_FLAGS_49, 0x10u);
        clear_bit8(hitter + OBJ_FLAGS_49, 0x20u);
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(anim | 0x14u));
    clear_bit8(self + OBJ_FLAGS_49, 0x40u);
    clear_bit8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w8(self + OBJ_FLAGS_48, 0u);
    sor2_w16(self + OBJ_STATE, 0x0Au);
    sor2_w16(self + OBJ_92, 2u);
    sor2_w32(self + OBJ_SPEED_Y, 0xFFFAC400u);
    sor2_knock_off_linked(self);
    return true;
}

/*
 * @inside $00552C (no @routine tag; see the top of this file)
 *
 * When `self` (A2) is held (bit 4 of +$49) or holding (bit 5), start its
 * throw and return true (the original returns past its caller). Held:
 * free its slot chain ($00570A) when +$1F > 0, clear bit 0 of +$48,
 * $011BA2, +$3A = $0A; facing the holder +$8A the other way (bit 0 of
 * the two animations differs): animation | $0C, state $0C; else | $0E,
 * state $0E. Holding (bit 4 clear): $011BA2, +$3A = $14, and with A3 =
 * +$86 (the held object): bit 0 of the animations differs: animation |
 * 8, state $1A, +$72 = 0, X offsets THROW_X_FACING; else | $0A, state
 * $1C, THROW_X_AWAY. Then +$53 = 0, X +$20 = A3's X + the word at
 * offsets + ((animation & 1) + kind +$0C) * 2, Y +$24 = A3's Y + 1.
 * Neither bit: false at once. Its caller $00BD06 reads no register it
 * leaves (D0-D2, D6.B, A0, A3).
 */
bool sor2_hold_reaction(uint32_t self) {
    const uint8_t f = sor2_r8(self + OBJ_FLAGS_49);
    if ((f & 0x10u) != 0u) {
        free_chain_if_any(self);
        clear_bit8(self + OBJ_FLAGS_48, 0x01u);
        sor2_knock_off_linked(self);
        sor2_w16(self + OBJ_3A, 0x0Au);
        const uint32_t holder = sor2_r32(self + OBJ_HELD_BY);
        if (((sor2_r16(self + OBJ_ANIM) ^ sor2_r16(holder + OBJ_ANIM)) & 1u) != 0u) {
            sor2_w16(self + OBJ_ANIM, anim_with(self, 0x0Cu));
            sor2_w16(self + OBJ_STATE, 0x0Cu);
        } else {
            sor2_w16(self + OBJ_ANIM, anim_with(self, 0x0Eu));
            sor2_w16(self + OBJ_STATE, 0x0Eu);
        }
        return true;
    }
    if ((f & 0x20u) == 0u) return false;
    sor2_knock_off_linked(self);
    sor2_w16(self + OBJ_3A, 0x14u);
    const uint32_t held = sor2_r32(self + OBJ_HOLDING);
    uint32_t offsets;
    if (((sor2_r16(self + OBJ_ANIM) ^ sor2_r16(held + OBJ_ANIM)) & 1u) != 0u) {
        sor2_w16(self + OBJ_ANIM, anim_with(self, 0x08u));
        sor2_w16(self + OBJ_STATE, 0x1Au);
        sor2_w16(self + OBJ_72, 0u);
        offsets = THROW_X_FACING;
    } else {
        sor2_w16(self + OBJ_ANIM, anim_with(self, 0x0Au));
        sor2_w16(self + OBJ_STATE, 0x1Cu);
        offsets = THROW_X_AWAY;
    }
    sor2_w8(self + OBJ_53, 0u);
    const uint16_t i = (uint16_t)(((sor2_r16(self + OBJ_ANIM) & 1u) + sor2_r16(self + OBJ_KIND)) * 2u);
    const uint16_t dx = sor2_be16(sor2_data((uint32_t)((int32_t)offsets + (int16_t)i), 2u));
    sor2_w16(self + OBJ_X, (uint16_t)(sor2_r16(held + OBJ_X) + dx));
    sor2_w16(self + OBJ_Y, (uint16_t)(sor2_r16(held + OBJ_Y) + 1u));
    return true;
}

static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/* A word or long of a table at `table` + the signed word `i`. */
static uint16_t table16(uint32_t table, uint16_t i) {
    return sor2_be16(sor2_data((uint32_t)((int32_t)table + (int16_t)i), 2u));
}
static uint32_t table32(uint32_t table, uint16_t i) {
    return sor2_be32(sor2_data((uint32_t)((int32_t)table + (int16_t)i), 4u));
}

/*
 * @inside $00ADC0 (no @routine tag: its jump returns past its caller, ADDQ.W
 * #4,A7; RTS, so replays cannot stop there; checked through $00BD06).
 * With button bit 6 (D7) a jump starts and it returns true (the caller
 * returns at once): +$AE = 0, bit 4 of +$48 cleared; straight up (no
 * left or right): bit 7 of +$49 cleared, Y speed $FFFD0000, animation |
 * $46, state $24, the kind's sound from JUMP_SOUNDS; with left or right:
 * Y speed from JUMP_SPEED_Y, animation | $4A, state $28, and sound $0229
 * (kind 0), $0226 (kind 4) or, with bit 7 of +$49 cleared, $022A (kind
 * 6). Without bit 6: false, nothing changed.
 *
 * @inside $00AE3A: not an entry but this code from its BNE on (the
 * kind's sounds and the return past the caller), reached by falling
 * through from the CMP #0,$0C(A2) at $00AE34 (whose Z it reads). The
 * scope's tracker lists it among the player state dispatch's targets;
 * the route 1p-grapple reaches it from $00ADC0 (the first 32 of 128 passes
 * from 2405 on, returning to $00C040 or $00C266), and no state slot of
 * the tables at $00B4C4 points at it within the tables.
 */
static bool special_from_ground(uint32_t self, uint16_t buttons) {
    if ((buttons & 0x40u) == 0u) return false;
    sor2_w16(self + OBJ_AE, 0u);
    clear_bit8(self + OBJ_FLAGS_48, 0x10u);
    if ((buttons & (BTN_LEFT | BTN_RIGHT)) == 0u) {
        clear_bit8(self + OBJ_FLAGS_49, 0x80u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);
        set_anim(self, 0x46u);
        sor2_w16(self + OBJ_STATE, 0x24u);
        sor2_sound_request(table16(JUMP_SOUNDS, sor2_r16(self + OBJ_KIND)));
        return true;
    }
    sor2_w32(self + OBJ_SPEED_Y, table32(JUMP_SPEED_Y, (uint16_t)(sor2_r16(self + OBJ_KIND) * 2u)));
    set_anim(self, 0x4Au);
    sor2_w16(self + OBJ_STATE, 0x28u);
    if (sor2_r16(self + OBJ_KIND) == 0u) sor2_sound_request(0x0229u);
    if (sor2_r16(self + OBJ_KIND) == 4u) sor2_sound_request(0x0226u);
    if (sor2_r16(self + OBJ_KIND) == 6u) {
        clear_bit8(self + OBJ_FLAGS_49, 0x80u);
        sor2_sound_request(0x022Au);
    }
    return true;
}

/*
 * @inside $00ADB0 (no @routine tag, as $00ADC0, which it falls into): on the
 * ground (+$5E zero) with health +$80 above 8, $00ADC0; else false. Also
 * called by $00C25E (sor2_player_states.c).
 */
bool sor2_special_if_able(uint32_t self, uint16_t buttons) {
    if (sor2_r16(self + OBJ_HEIGHT) != 0u || sor2_r16(self + OBJ_HEALTH) <= 8u) return false;
    return special_from_ground(self, buttons);
}

/*
 * The low word of D3 that $0052B4 (sor2_find_grab, just called, which
 * returned `found`) leaves: $0053EA's, self's half depth +$6A, doubled
 * when its depth difference is not negative, for the last object it
 * compared; else `d3` unchanged. Only the left walk after the right
 * (both buttons at once) reads it.
 */
static uint16_t find_grab_d3(uint32_t self, uint32_t found, uint16_t d3) {
    const uint16_t half = sor2_r16(self + OBJ_HALF_DEPTH);
    for (uint32_t o = GRAB_FIRST; o < GRAB_FIRST + GRAB_COUNT * GRAB_SIZE; o += GRAB_SIZE) {
        if (o == found) return (uint16_t)(half * 2u);
        const uint8_t flags = sor2_r8(o + OBJ_FLAGS_49);
        if (o == self || sor2_r16(o + OBJ_50) != 0u || (flags & 0x80u) == 0u || (flags & 0x30u) != 0u ||
            sor2_r16(o + OBJ_HEIGHT) != 0u) {
            continue;
        }
        const uint16_t d = (uint16_t)((uint16_t)(half + sor2_r16(self + OBJ_Y)) -
                                      (uint16_t)(sor2_r16(o + OBJ_Y) - sor2_r16(o + OBJ_HALF_DEPTH)));
        d3 = (d & 0x8000u) != 0u ? half : (uint16_t)(half * 2u);
    }
    return d3;
}

/* The attack button (D7 bit 4) without a held throw: a weapon swing, a
 * pick-up ($00497C) or a combo hit. From $00BF4E. */
static void attack(uint32_t self) {
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u && sor2_r16(self + OBJ_WEAPON) == 0x46u) {
        sor2_w16(self + OBJ_STATE, 0x2Eu);
        set_anim(self, 0x58u);
        sor2_sound_request(0x0424u);
        return;
    }
    if (sor2_pick_up(self)) {
        clear_bit8(self + OBJ_FLAGS_49, 0x80u);
        set_anim(self, 0x1Cu);
        sor2_w16(self + OBJ_STATE, 0x2Cu);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u) {
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
        const uint32_t weapon = sor2_r32(self + OBJ_LINKED);
        const uint16_t add = (uint16_t)(sor2_r16(weapon + OBJ_KIND) + 0x18u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + add));
        sor2_w16(self + OBJ_STATE, 0x30u);
        const uint16_t anim = (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu);
        if (anim == 0x56u) {
            sor2_sound_request(0x0423u);
        } else if (anim == 0x5Au) {
            sor2_sound_request(0x021Cu);
        }
        return;
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    const uint16_t combo = sor2_r16(self + OBJ_COMBO);
    uint16_t add = table16(COMBO_ANIMS, combo);
    if (combo == 6u && sor2_r8(self + OBJ_TIMER) >= 0x0Eu) add = (uint16_t)(add + 2u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + add));
    sor2_w16(self + OBJ_STATE, 0x14u);
    sor2_w8(self + OBJ_TIMER, 0x10u);
    sor2_w8(self + OBJ_9F, 0u);
    sor2_sound_request(0x0420u);
}

/* +$48 bit 4 (holding a grabbed enemy) without the attack button: the
 * throw for kind 6 with right or left; from $00BEA8. */
static void hold_kind6(uint32_t self, uint16_t buttons) {
    if ((buttons & BTN_RIGHT) != 0u) {
        if ((buttons & 0x0008u) != 0u) sor2_sound_request(0x0435u);
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + 0x00034000u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) {
            sor2_w16(self + OBJ_AE, 0u);
            clear_bit8(self + OBJ_FLAGS_48, 0x10u);
        }
        sor2_w16(self + OBJ_ANIM, 0x51u);
        sor2_w16(self + OBJ_AE, 2u);
        (void)sor2_find_grab(self);
        return;
    }
    if ((buttons & BTN_LEFT) != 0u) {
        if ((buttons & 0x0004u) != 0u) sor2_sound_request(0x0435u);
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) - 0x00034000u);
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) {
            sor2_w16(self + OBJ_AE, 0u);
            clear_bit8(self + OBJ_FLAGS_48, 0x10u);
        }
        sor2_w16(self + OBJ_ANIM, 0x50u);
        sor2_w16(self + OBJ_AE, 2u);
        (void)sor2_find_grab(self);
        return;
    }
    sor2_w16(self + OBJ_AE, 0u);
    clear_bit8(self + OBJ_FLAGS_48, 0x10u);
}

/*
 * @routine $00BD06
 *
 * The player `self` (A2) standing or walking, with its buttons `buttons`
 * (D7.W). First the hit and hold reactions ($00541A, $00552C; when one
 * is taken the original returns past this handler, so it returns). Then
 * the timer +$9E counts down, or +$9C is cleared when it is 0, and the
 * animation keeps only its facing bit. In order, the first that holds:
 *  - (D7 & $3030) above $3000 (a special): with a weapon (+$32 bit 0)
 *    state $2E, animation | $58 and sound $0424; else animation | $4C,
 *    state $14, +$9E = $10, +$9C = 0, +$48 bit 2 cleared, Y speed
 *    $FFFD0000;
 *  - +$59 set: animation | $62, state $14, sound $0420;
 *  - button bit 5: +$4B = D7 >> 8, +$3A = 4, animation | 4, state $18, Y
 *    speed from SPECIAL_SPEED_Y by kind, +$2A = 0, sound $0421;
 *  - +$48 bit 4 (holding) with button bit 4: the throw (+$4B = +$52,
 *    animation | $48, state $26, +$9C = 0, +$9E = $10, +$9F = 0, +$2A =
 *    $50000, Y speed $FFFC0000; kinds 0, 2, 4 clear +$49 bit 7 and
 *    request $0434, $0216, $0225); holding without it, kind 6:
 *    hold_kind6;
 *  - button bit 4: attack;
 *  - a special, A pressed ($00ADB0, which returns past this handler when it starts);
 *  - the walk: speed = the kind's word at WALK_SPEEDS << 8. Right
 *    (bit 11): +$AE cleared when bit 0 of +$0F is clear, animation bit 0
 *    set, and unless +$9E is set (then done) X speed +$40 += speed,
 *    animation 3, $0052B4. Left (bit 10) the same mirrored (+$AE cleared
 *    when bit 0 of +$0F is set, bit 0 cleared, -= speed, animation 2).
 *    Then, unless +$9E is set, up (bit 9) or else down (bit 8): +$44 +=
 *    or -= speed / 2, animation | 2, $0052B4.
 * The jumps to the sound request and to $0052B4 at the ends of paths are
 * calls here. $00ADB0 and $00ADC0 (sor2_special_if_able, special_from_ground) are
 * lifted here only, with no spec of their own, since they return past
 * their caller; host parity checks them, $00541A and $00552C through
 * this entry's spec. Its callers, the dispatchers $00B44E and $00B4CC
 * (JSR (A0)), go on to $001B3C and code that loads D0-D2 and D4-D7
 * before reading them; this handler returns nothing.
 */
void sor2_player_walk(uint32_t self, uint16_t buttons) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    const uint8_t timer = sor2_r8(self + OBJ_TIMER);
    if (timer != 0u) {
        sor2_w8(self + OBJ_TIMER, (uint8_t)(timer - 1u));
    } else {
        sor2_w16(self + OBJ_COMBO, 0u);
    }
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    if ((buttons & 0x3030u) > 0x3000u) {
        if ((sor2_r8(self + OBJ_FLAGS_32) & 0x01u) != 0u) {
            sor2_w16(self + OBJ_STATE, 0x2Eu);
            set_anim(self, 0x58u);
            sor2_sound_request(0x0424u);
            return;
        }
        set_anim(self, 0x4Cu);
        sor2_w16(self + OBJ_STATE, 0x14u);
        sor2_w8(self + OBJ_TIMER, 0x10u);
        sor2_w16(self + OBJ_COMBO, 0u);
        clear_bit8(self + OBJ_FLAGS_48, 0x04u);
        sor2_w32(self + OBJ_SPEED_Y, 0xFFFD0000u);
        return;
    }
    if (sor2_r8(self + OBJ_59) != 0u) {
        set_anim(self, 0x62u);
        sor2_w16(self + OBJ_STATE, 0x14u);
        sor2_sound_request(0x0420u);
        return;
    }
    if ((buttons & 0x0020u) != 0u) {
        sor2_w8(self + OBJ_4B, (uint8_t)(buttons >> 8));
        sor2_w16(self + OBJ_3A, 4u);
        set_anim(self, 0x04u);
        sor2_w16(self + OBJ_STATE, 0x18u);
        sor2_w32(self + OBJ_SPEED_Y, table32(SPECIAL_SPEED_Y, (uint16_t)(sor2_r16(self + OBJ_KIND) * 2u)));
        sor2_w32(self + OBJ_SPEED_2A, 0u);
        sor2_sound_request(0x0421u);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x10u) != 0u) {
        if ((buttons & 0x0010u) != 0u) {
            sor2_w8(self + OBJ_4B, sor2_r8(self + OBJ_52));
            set_anim(self, 0x48u);
            sor2_w16(self + OBJ_STATE, 0x26u);
            sor2_w16(self + OBJ_COMBO, 0u);
            sor2_w8(self + OBJ_TIMER, 0x10u);
            sor2_w8(self + OBJ_9F, 0u);
            sor2_w32(self + OBJ_SPEED_2A, 0x00050000u);
            sor2_w32(self + OBJ_SPEED_Y, 0xFFFC0000u);
            static const uint16_t throw_sound[3] = {0x0434u, 0x0216u, 0x0225u};
            const uint16_t kind = sor2_r16(self + OBJ_KIND);
            if (kind == 0u || kind == 2u || kind == 4u) {
                clear_bit8(self + OBJ_FLAGS_49, 0x80u);
                sor2_sound_request(throw_sound[kind / 2u]);
            }
            return;
        }
        if (sor2_r16(self + OBJ_KIND) == 6u) {
            hold_kind6(self, buttons);
            return;
        }
    }
    if ((buttons & 0x0010u) != 0u) {
        attack(self);
        return;
    }
    if (sor2_special_if_able(self, buttons)) return;
    uint32_t speed = (uint32_t)table16(WALK_SPEEDS, sor2_r16(self + OBJ_KIND)) << 8;
    const uint32_t half = speed >> 1;
    if ((buttons & BTN_RIGHT) != 0u) {
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) == 0u) sor2_w16(self + OBJ_AE, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) | 1u));
        if (sor2_r8(self + OBJ_TIMER) != 0u) return;
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) + speed);
        sor2_w16(self + OBJ_ANIM, 3u);
        const uint32_t found = sor2_find_grab(self);
        speed = (speed & 0xFFFF0000u) | find_grab_d3(self, found, (uint16_t)speed);
    }
    if ((buttons & BTN_LEFT) != 0u) {
        if ((sor2_r8(self + OBJ_FACING) & 0x01u) != 0u) sor2_w16(self + OBJ_AE, 0u);
        sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 0xFFFEu));
        if (sor2_r8(self + OBJ_TIMER) != 0u) return;
        sor2_w32(self + OBJ_SPEED_X, sor2_r32(self + OBJ_SPEED_X) - speed);
        sor2_w16(self + OBJ_ANIM, 2u);
        (void)sor2_find_grab(self);
    }
    if (sor2_r8(self + OBJ_TIMER) != 0u) return;
    if ((buttons & BTN_UP) != 0u) {
        sor2_w32(self + OBJ_SPEED_DEPTH, sor2_r32(self + OBJ_SPEED_DEPTH) + half);
        set_anim(self, 0x02u);
        (void)sor2_find_grab(self);
    } else if ((buttons & BTN_DOWN) != 0u) {
        sor2_w32(self + OBJ_SPEED_DEPTH, sor2_r32(self + OBJ_SPEED_DEPTH) - half);
        set_anim(self, 0x02u);
        (void)sor2_find_grab(self);
    }
}
