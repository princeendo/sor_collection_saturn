/*
 * Player state handlers that the per-kind state tables of the dispatchers
 * $00B47A and $00B516 reach (M2.2b): a moving attack ($00AEF4), a leaping
 * attack ($00B0AA), the jump ($00C0F2), the reel after a hit ($00C25E)
 * and a combo hit ($00C468).
 *
 * `d3` is the dispatcher's D3.B, which $004CBE passes to $0048E6 as the
 * attack's height when the frame has no box. `buttons` is the
 * dispatcher's D7.W. The dispatchers go on to $001B3C and to code that
 * loads D0-D7 before reading them, so these handlers return nothing.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,      /* word */
    OBJ_KIND = 0x0Cu,       /* word: the character, 0-6 in twos */
    OBJ_ANIM = 0x0Eu,       /* word; bit 0 (byte +$0F): faces left */
    OBJ_FACING = 0x0Fu,
    OBJ_16 = 0x16u,         /* word */
    OBJ_FRAME = 0x18u,      /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,   /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_X = 0x2Au,    /* long: the jump's X speed (16.16) */
    OBJ_SPEED_Y = 0x2Eu,    /* long: the height's speed (16.16) */
    OBJ_3A = 0x3Au,         /* word: frames before the jump can steer */
    OBJ_X_FINE = 0x40u,     /* long: X (16.16); its word is X */
    OBJ_DEPTH_SPEED = 0x44u, /* long */
    OBJ_FLAGS_48 = 0x48u,   /* bit 1 an air attack, 2 landed, 5, 7 */
    OBJ_FLAGS_49 = 0x49u,   /* bit 1 the attack hit, 4 held, 7 */
    OBJ_FREEZE = 0x4Au,     /* byte: hit-stop frames */
    OBJ_STEER = 0x4Bu,      /* byte: buttons' high byte; bit 2 left, 3 right */
    OBJ_X_STEP = 0x5Au,     /* long; its word moves X once ($00B4CC) */
    OBJ_HEIGHT = 0x5Eu,     /* long: the height (16.16; negative: in the air) */
    OBJ_COMBO = 0x9Cu,      /* word: the combo's step, 0-6 in twos */
    OBJ_FLAG_9E = 0x9Eu,    /* byte */
    OBJ_COMBO_HIT = 0x9Fu,  /* byte: $FF when the combo's hit landed */
    AIR_SOUNDS = 0x00C256u, /* words by kind: the air attack's sound */
    COMBO_STEPS = 0x00C572u, /* words by frame and facing: kind 4's X steps */
    GRAVITY = 0x4000u,
    STEER_STEP = 0x4000u,
    STEER_MAX = 0x20000u,
    DASH_STEP = 0x18000u,
    SOUND_LAND = 0x0422u,
    /* buttons (D7.W) */
    BTN_STEER = 0x000Cu, /* bits 2 and 3 */
    BTN_ATTACK = 0x0010u,
    BTN_UP = 0x0200u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }
static void set_anim(uint32_t self, uint16_t bits) {
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) | bits));
}

/* Count the hit-stop +$4A down: true while it ran (the state returns). */
static bool frozen(uint32_t self) {
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n == 0u) return false;
    sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
    return true;
}

/* Stand again (state 2, the facing kept). */
static void stand(uint32_t self) {
    set_anim(self, 0u);
    sor2_w16(self + OBJ_STATE, 2u);
}

/* The height moves by its speed, which gravity raises; true when the new
 * speed is not negative and the new height not negative (on the ground). */
static bool fall(uint32_t self) {
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    const uint32_t next = speed + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Y, next);
    return (next & 0x80000000u) == 0u && (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u;
}

/* Land: +$48 bit 2, sound $0422. */
static void land(uint32_t self) {
    or8(self + OBJ_FLAGS_48, 0x04u);
    sor2_sound_request(SOUND_LAND);
}

/* X (+$40's word) by 2: forward (`plus`) or back. */
static void step_x(uint32_t self, bool plus) {
    const uint16_t x = sor2_r16(self + OBJ_X_FINE);
    sor2_w16(self + OBJ_X_FINE, plus ? (uint16_t)(x + 2u) : (uint16_t)(x - 2u));
}

/*
 * @routine $00AEF4
 *
 * An attack of `self` (A2) that moves with the held direction: the hit
 * and hold reactions ($00541A, $00552C) first, then the hit-stop +$4A,
 * then the hit test ($004CBE, with the dispatcher's D3.B `d3`). At the
 * animation's last frame it stands (height 0, +$9E 0). Up to frame 3
 * (signed) it sets +$49 bit 7; on frames 4 to 9 X (+$40, 16.16) moves
 * 1.5 right with bit 3 of +$4B, else 1.5 left with bit 2. Its callers
 * ($00B47A, $00B516) read no register it leaves (D6.B).
 */
void sor2_moving_attack_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (frozen(self)) return;
    sor2_hit_test(self, d3);
    if (last_frame(self)) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        stand(self);
        sor2_w8(self + OBJ_FLAG_9E, 0u);
        return;
    }
    const int16_t frame = (int16_t)sor2_r16(self + OBJ_FRAME);
    if (frame <= 3) {
        or8(self + OBJ_FLAGS_49, 0x80u);
        return;
    }
    if (frame > 9) return;
    const uint8_t steer = sor2_r8(self + OBJ_STEER);
    if ((steer & 0x08u) != 0u) {
        sor2_w32(self + OBJ_X_FINE, sor2_r32(self + OBJ_X_FINE) + DASH_STEP);
    } else if ((steer & 0x04u) != 0u) {
        sor2_w32(self + OBJ_X_FINE, sor2_r32(self + OBJ_X_FINE) - DASH_STEP);
    }
}

/*
 * @routine $00B0AA
 *
 * A leaping attack of `self` (A2): the reactions and the hit-stop as
 * $00AEF4; at the animation's last frame it stands (+$48 bit 2 cleared,
 * height 0, +$9E 0); once landed (+$48 bit 2) it only waits. Otherwise
 * the hit test ($004CBE, `d3`), and up to frame 7 (signed) the height
 * falls ($4000 gravity). A speed not negative sets +$49 bit 7, and with
 * the height not negative it lands (+$48 bit 2, sound $0422, height 0);
 * else X (+$40's word) moves 2, forward when +$0F bit 0 is set. Its
 * callers ($00B47A, $00B516) read no register it leaves.
 */
void sor2_leap_attack_state(uint32_t self, uint8_t d3) {
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (frozen(self)) return;
    if (last_frame(self)) {
        clear8(self + OBJ_FLAGS_48, 0x04u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        stand(self);
        sor2_w8(self + OBJ_FLAG_9E, 0u);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) return;
    sor2_hit_test(self, d3);
    if ((int16_t)sor2_r16(self + OBJ_FRAME) > 7) return;
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    const uint32_t next = speed + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Y, next);
    if ((next & 0x80000000u) == 0u) {
        or8(self + OBJ_FLAGS_49, 0x80u);
        if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u) {
            land(self);
            sor2_w32(self + OBJ_HEIGHT, 0u);
            return;
        }
    }
    step_x(self, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u);
}

/*
 * The hit test ($004CBE) and the D7.W it leaves: $0048E6 sets D7.W to the
 * box's hit sound when the frame has a box (hit_sound is then nonzero),
 * else D7.W is the caller's `d7`; nothing else in $004CBE writes D7.
 * It also leaves D6.W, the small objects' count (sor2_hit_test_d6).
 * Taking the box first writes +$62, +$64 and +$28 as the hit test's own
 * $0048E6 then writes them again, from the same fields.
 */
static uint16_t hit_test_d7(uint32_t self, uint8_t d3, uint16_t d7, uint16_t *d6) {
    const sor2_attack_t box = sor2_attack_box(self, d3);
    *d6 = sor2_hit_test_d6(self, d3);
    return box.hit_sound != 0u ? box.hit_sound : d7;
}

/*
 * @routine $00C0F2
 *
 * The jump of `self` (A2) with the dispatcher's buttons (D7.W): the
 * reactions and the hit-stop as $00AEF4; during an air attack (+$48 bit
 * 1) the hit test ($004CBE, `d3`), after which D7.W may be the attack's
 * hit sound (hit_test_d7). Landed (+$48 bit 2): at the animation's last
 * frame it stands and clears bit 2. In the air, +$3A counts down; until
 * it goes negative, bit 2 or 3 of D7 stores D7.W's high byte in +$4B.
 * Then the height falls ($4000 gravity) and, with speed and height not
 * negative, it lands: animation | $1E, sound $0422, +$44 and height 0;
 * when +$48 bit 1 was set (cleared) and bit 5 clear (cleared), animation
 * + 2 when +$4B & $0C. In the air, with s = +$4B & $0C: the attack
 * button (D7 bit 4) without +$48 bit 1 sets it, animation | $34 + 2 when
 * s, the kind's sound (AIR_SOUNDS), and with D7 bit 9 animation | $38 and
 * +$48 bit 5. Then s bit 3 adds $4000 to the X speed +$2A (stored below
 * $20000), else bit 2 takes $4000 off (stored above -$20000), and X +$40
 * moves by the new speed, stored or not; neither bit: X stays. In the air
 * D6 (`*d6`): D6.B = +$49 first ($00541A/$00552C read it), the hit
 * test's D6.W after it, and s in D6.B after the steer read ($00C152) or a
 * landing with bit 1 and not bit 5 ($00C224), its upper byte kept. An area
 * end's line-up ($008550, through $00B44E) passes to $008812; its callers
 * ($00B47A, $00B516) read no other register it leaves (D0, D1).
 */
void sor2_jump_state(uint32_t self, uint8_t d3, uint16_t buttons, uint16_t *d6) {
    *d6 = (uint16_t)((*d6 & 0xFF00u) | sor2_r8(self + OBJ_FLAGS_49)); /* $00541A, $00552C: D6.B = +$49 */
    if (sor2_hit_reaction(self)) return;
    if (sor2_hold_reaction(self)) return;
    if (frozen(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x02u) != 0u) buttons = hit_test_d7(self, d3, buttons, d6);
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) {
        if (!last_frame(self)) return;
        stand(self);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        return;
    }
    const uint16_t wait = (uint16_t)(sor2_r16(self + OBJ_3A) - 1u);
    sor2_w16(self + OBJ_3A, wait);
    if ((wait & 0x8000u) == 0u) {
        if ((buttons & BTN_STEER) != 0u) sor2_w8(self + OBJ_STEER, (uint8_t)(buttons >> 8));
        return;
    }
    if (fall(self)) {
        land(self);
        set_anim(self, 0x1Eu);
        sor2_w32(self + OBJ_DEPTH_SPEED, 0u);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        const uint8_t f = sor2_r8(self + OBJ_FLAGS_48);
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(f & ~0x02u));
        if ((f & 0x02u) == 0u) return;
        sor2_w8(self + OBJ_FLAGS_48, (uint8_t)(f & ~0x22u));
        if ((f & 0x20u) != 0u) return;
        *d6 = (uint16_t)((*d6 & 0xFF00u) | (sor2_r8(self + OBJ_STEER) & 0x0Cu));
        if ((sor2_r8(self + OBJ_STEER) & 0x0Cu) != 0u) {
            sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + 2u));
        }
        return;
    }
    const uint8_t steer = (uint8_t)(sor2_r8(self + OBJ_STEER) & 0x0Cu);
    *d6 = (uint16_t)((*d6 & 0xFF00u) | steer);
    if ((buttons & BTN_ATTACK) != 0u && (sor2_r8(self + OBJ_FLAGS_48) & 0x02u) == 0u) {
        or8(self + OBJ_FLAGS_48, 0x02u);
        set_anim(self, 0x34u);
        const uint32_t at = (uint32_t)((int32_t)AIR_SOUNDS + (int16_t)sor2_r16(self + OBJ_KIND));
        sor2_sound_request(sor2_be16(sor2_data(at, 2u)));
        if (steer != 0u) sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) + 2u));
        if ((buttons & BTN_UP) != 0u) {
            set_anim(self, 0x38u);
            or8(self + OBJ_FLAGS_48, 0x20u);
        }
    }
    uint32_t speed = sor2_r32(self + OBJ_SPEED_X);
    if ((steer & 0x08u) != 0u) {
        speed += STEER_STEP;
        if ((int32_t)speed < (int32_t)STEER_MAX) sor2_w32(self + OBJ_SPEED_X, speed);
    } else if ((steer & 0x04u) != 0u) {
        speed -= STEER_STEP;
        if ((int32_t)speed > -(int32_t)STEER_MAX) sor2_w32(self + OBJ_SPEED_X, speed);
    } else {
        return;
    }
    sor2_w32(self + OBJ_X_FINE, sor2_r32(self + OBJ_X_FINE) + speed);
}

/*
 * @routine $00C25E
 *
 * The reel after a hit (state 4) of `self` (A2) with the dispatcher's
 * buttons (D7.W): +$5A cleared, then a special ($00ADB0, sor2_special_if_able)
 * or the hit reaction ($00541A) ends it; from animation $12 (unsigned)
 * the hold reaction ($00552C) too. With +$48 bit 7, or at the
 * animation's last frame with +$49 bit 4 (held), animation | $0C and
 * state $0C; at the last frame otherwise it stands. Its callers
 * ($00B47A, $00B516) read no register it leaves.
 */
void sor2_hit_reel_state(uint32_t self, uint16_t buttons) {
    sor2_w32(self + OBJ_X_STEP, 0u);
    if (sor2_special_if_able(self, buttons)) return;
    if (sor2_hit_reaction(self)) return;
    if (sor2_r16(self + OBJ_ANIM) >= 0x12u && sor2_hold_reaction(self)) return;
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x80u) == 0u) {
        if (!last_frame(self)) return;
        if ((sor2_r8(self + OBJ_FLAGS_49) & 0x10u) == 0u) {
            stand(self);
            return;
        }
    }
    set_anim(self, 0x0Cu);
    sor2_w16(self + OBJ_STATE, 0x0Cu);
}

/*
 * @routine $00C468
 *
 * A combo hit of `self` (A2). At the animation's last frame: height 0,
 * +$48 bit 2 cleared, X +$40's word = +$5A's word and +$5A's word 0, it
 * stands, and the combo +$9C goes 2 further when the hit landed (+$9F),
 * else, or at step 6, back to 0 (the original also tests the new
 * animation against $4C/$4D, which standing never is). Otherwise: kind 4 in
 * animation $3E/$3F takes +$5A's word (the X step $00B4CC adds) from
 * COMBO_STEPS by facing and frame (less 1 when +$16 is 1); kind 6 in
 * animation $4C/$4D, before landing (+$48 bit 2) and up to frame 6
 * (signed), falls ($4000 gravity) and lands (+$48 bit 2, sound $0422,
 * height 0) or moves X 2, back when +$0F bit 0 is set; landed, its
 * height is 0. Then the hit reaction ($00541A) and the hit test
 * ($004CBE, `d3`): a hit (+$49 bit 1) sets +$9F to $FF. Its callers
 * ($00B47A, $00B516) read no register it leaves (D0, D1, A0).
 */
void sor2_combo_attack_state(uint32_t self, uint8_t d3) {
    if (last_frame(self)) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        sor2_w16(self + OBJ_X_FINE, sor2_r16(self + OBJ_X_STEP));
        sor2_w16(self + OBJ_X_STEP, 0u);
        stand(self);
        const uint16_t combo = sor2_r16(self + OBJ_COMBO);
        if (sor2_r8(self + OBJ_COMBO_HIT) == 0u || (sor2_r16(self + OBJ_ANIM) >> 1) == 0x26u || combo == 6u) {
            sor2_w16(self + OBJ_COMBO, 0u);
        } else {
            sor2_w16(self + OBJ_COMBO, (uint16_t)(combo + 2u));
        }
        return;
    }
    const uint16_t kind = sor2_r16(self + OBJ_KIND);
    if (kind == 4u && (sor2_r16(self + OBJ_ANIM) >> 1) == 0x1Fu) {
        uint16_t frame = sor2_r16(self + OBJ_FRAME);
        if (sor2_r16(self + OBJ_16) == 1u) frame = (uint16_t)(frame - 1u);
        const uint16_t i = (uint16_t)((sor2_r16(self + OBJ_ANIM) & 1u) * 2u + (uint16_t)(frame << 2));
        sor2_w16(self + OBJ_X_STEP, sor2_be16(sor2_data((uint32_t)((int32_t)COMBO_STEPS + (int16_t)i), 2u)));
    }
    if (sor2_r16(self + OBJ_KIND) == 6u && (sor2_r16(self + OBJ_ANIM) >> 1) == 0x26u) {
        if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) {
            sor2_w32(self + OBJ_HEIGHT, 0u);
        } else if ((int16_t)sor2_r16(self + OBJ_FRAME) <= 6) {
            if (fall(self)) {
                land(self);
                sor2_w32(self + OBJ_HEIGHT, 0u);
            } else {
                step_x(self, (sor2_r8(self + OBJ_FACING) & 0x01u) == 0u);
            }
        }
    }
    if (sor2_hit_reaction(self)) return;
    sor2_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) sor2_w8(self + OBJ_COMBO_HIT, 0xFFu);
}
