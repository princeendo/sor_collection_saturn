/*
 * Object states while attacking or leaping (M2.2b): handlers that the
 * per-kind state tables dispatch to ($00B47A, $00B516).
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,       /* word: 2 standing */
    OBJ_KIND = 0x0Cu,        /* word */
    OBJ_ANIM = 0x0Eu,        /* word; bit 0 (byte +$0F): the facing */
    OBJ_FACING = 0x0Fu,
    OBJ_FRAME = 0x18u,       /* word: the animation frame */
    OBJ_FLAGS_1E = 0x1Eu,    /* bit 0: the animation's last frame was shown */
    OBJ_SPEED_Y = 0x2Eu,     /* long: the height's speed (16.16) */
    OBJ_X_FINE = 0x40u,      /* long: X (16.16); its word is X */
    OBJ_X_SPEED = 0x44u,     /* long */
    OBJ_FLAGS_48 = 0x48u,    /* bit 2: landed */
    OBJ_FLAGS_49 = 0x49u,    /* bit 1 the attack hit, 4, 5, 7 in play */
    OBJ_FREEZE = 0x4Au,      /* byte: hit-stop frames */
    OBJ_HEIGHT = 0x5Eu,      /* long: the height (16.16; negative: in the air) */
    OBJ_HEALTH = 0x80u,      /* word: the health */
    OBJ_FLAGS_9B = 0x9Bu,    /* bit 0 */
    OBJ_FLAG_9E = 0x9Eu,     /* byte */
    OBJ_HIT_LANDED = 0xA6u,  /* byte: $FF when the attack hit */
    LEAP_POINTS = 0x00C97Bu, /* the end of the points a finished leap scores */
    GRAVITY = 0x4000u,
    LEAP_STEP = 0x18000u,    /* X +1.5 a frame (less 3 going back) */
    SOUND_LAND = 0x0422u,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static bool last_frame(uint32_t self) { return (sor2_r8(self + OBJ_FLAGS_1E) & 0x01u) != 0u; }

/* Count the hit-stop +$4A down: true while it ran (the state returns). */
static bool frozen(uint32_t self) {
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n == 0u) return false;
    sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
    return true;
}

/* Stand again at an attack's end; the health +$80 less 8 when the attack hit. */
static void attack_done(uint32_t self) {
    or8(self + OBJ_FLAGS_49, 0x80u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w8(self + OBJ_FLAG_9E, 0u);
    if (sor2_r8(self + OBJ_HIT_LANDED) == 0u) return;
    sor2_w8(self + OBJ_HIT_LANDED, 0u);
    sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) - 8u));
}

/* The hit test; +$A6 = $FF when it hit (+$49 bit 1). */
static void attack(uint32_t self, uint8_t d3) {
    sor2_hit_test(self, d3);
    if ((sor2_r8(self + OBJ_FLAGS_49) & 0x02u) != 0u) sor2_w8(self + OBJ_HIT_LANDED, 0xFFu);
}

/*
 * @routine $00AE96
 *
 * Axel's special (kind 2, state $24: A pressed with no direction,
 * $00ADC0) of `self` (A2): wait out the hit-stop +$4A, then run
 * the hit test ($004CBE, with the dispatcher's D3.B `d3`) each frame
 * until the animation's last frame, then stand (state 2, height 0). Its
 * callers (the state dispatch at $00B47A, $00B516) read no register it
 * leaves.
 */
void sor2_special_axel(uint32_t self, uint8_t d3) {
    if (frozen(self)) return;
    if (last_frame(self)) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        attack_done(self);
        return;
    }
    attack(self, d3);
}

/*
 * @routine $00AFF8
 *
 * Blaze's special (kind 4, state $24) of `self` (A2): as $00AE96, but
 * its end also clears +$48 bit 2, and once landed (+$48 bit 2) it only
 * waits. Up to frame 4 (signed) the height +$5E moves by the speed +$2E, which gravity raises
 * by $4000; while rising or in the air X (+$40's word) moves 1 forward
 * (back when +$0F bit 0 is set), and on reaching the ground it lands
 * (+$48 bit 2, sound $0422, height 0). Its callers ($00B47A, $00B516)
 * read no register it leaves.
 */
void sor2_special_blaze(uint32_t self, uint8_t d3) {
    if (frozen(self)) return;
    if (last_frame(self)) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        clear8(self + OBJ_FLAGS_48, 0x04u);
        attack_done(self);
        return;
    }
    if ((sor2_r8(self + OBJ_FLAGS_48) & 0x04u) != 0u) return;
    attack(self, d3);
    if ((int16_t)sor2_r16(self + OBJ_FRAME) > 4) return;
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    const uint32_t next = speed + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Y, next);
    if ((next & 0x80000000u) == 0u && (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u) {
        or8(self + OBJ_FLAGS_48, 0x04u);
        sor2_sound_request(SOUND_LAND);
        sor2_w32(self + OBJ_HEIGHT, 0u);
        return;
    }
    const uint16_t x = sor2_r16(self + OBJ_X_FINE);
    sor2_w16(self + OBJ_X_FINE, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u ? (uint16_t)(x - 1u) : (uint16_t)(x + 1u));
}

/*
 * @inside $00C836. Stand again after a leap or a hold: the code at
 * $00C836 that $00C900, $00C9B4 and the hold states in sor2_hold_states.c
 * ($00C77C, $00C86C, $00CA26, $00CC48) branch to. Sets +$49 bit 7 and
 * clears its bits 4 and 5, clears the height's word +$5E, +$48 bit 2 and
 * +$9B bit 0, keeps the facing of +$0E and sets state 2.
 */
void sor2_leap_done(uint32_t self) {
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)((sor2_r8(self + OBJ_FLAGS_49) | 0x80u) & ~0x30u));
    sor2_w16(self + OBJ_HEIGHT, 0u);
    clear8(self + OBJ_FLAGS_48, 0x04u);
    clear8(self + OBJ_FLAGS_9B, 0x01u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
}

/* A leap's frame: X +1.5 (-1.5 when `back`) except on frame 1, then the
 * height moves by its speed under gravity; on the ground the X speed
 * +$44 and the height are cleared. */
static void leap_step(uint32_t self, bool back) {
    if (sor2_r16(self + OBJ_FRAME) != 1u) {
        const uint32_t x = sor2_r32(self + OBJ_X_FINE) + LEAP_STEP;
        sor2_w32(self + OBJ_X_FINE, back ? x - 2u * LEAP_STEP : x);
    }
    const uint32_t speed = sor2_r32(self + OBJ_SPEED_Y);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + speed);
    const uint32_t next = speed + GRAVITY;
    sor2_w32(self + OBJ_SPEED_Y, next);
    if ((next & 0x80000000u) != 0u || (sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) != 0u) return;
    sor2_w32(self + OBJ_X_SPEED, 0u);
    sor2_w32(self + OBJ_HEIGHT, 0u);
}

/*
 * @routine $00C900
 *
 * A leap of `self` (A2), kind 4: clears +$49 bit 7; at the animation's
 * end it scores (the points ending at $00C97B, $001BB8) and stands
 * ($00C836). Otherwise, for kind 4 with animation $4E or more (unsigned)
 * up to frame 3 (unsigned), one leap_step, back when +$0F bit 0 is set.
 * Its callers ($00B47A, $00B516) read no register it leaves.
 */
void sor2_leap_kind4(uint32_t self) {
    clear8(self + OBJ_FLAGS_49, 0x80u);
    if (last_frame(self)) {
        sor2_add_score(self, LEAP_POINTS);
        sor2_leap_done(self);
        return;
    }
    if (sor2_r16(self + OBJ_KIND) != 4u || sor2_r16(self + OBJ_ANIM) < 0x4Eu || sor2_r16(self + OBJ_FRAME) > 3u) {
        return;
    }
    leap_step(self, (sor2_r8(self + OBJ_FACING) & 0x01u) != 0u);
}

/*
 * @routine $00C9B4
 *
 * The same for kind 2, any animation, up to frame 4 (unsigned), back
 * when +$0F bit 0 is clear. Its callers ($00B47A, $00B516) read no
 * register it leaves.
 */
void sor2_leap_kind2(uint32_t self) {
    clear8(self + OBJ_FLAGS_49, 0x80u);
    if (last_frame(self)) {
        sor2_add_score(self, LEAP_POINTS);
        sor2_leap_done(self);
        return;
    }
    if (sor2_r16(self + OBJ_KIND) != 2u || sor2_r16(self + OBJ_FRAME) > 4u) return;
    leap_step(self, (sor2_r8(self + OBJ_FACING) & 0x01u) == 0u);
}
