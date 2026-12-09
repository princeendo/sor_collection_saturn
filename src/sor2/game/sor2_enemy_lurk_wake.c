/*
 * Enemy states that wait out of sight until the screen or a player comes
 * near (M2.2c): kinds $18 (table $016B6A), $1E ($01907E) and $20
 * ($0199C0). The enemy dispatcher's tail $00DD9E calls each through its
 * kind's table (JSR (A0)) with the enemy in A2; with +$DE bit 4 set it
 * hands the D3.B a handler leaves to the next one.
 */
#include "sor2_game.h"

SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word */
    OBJ_0A = 0x0Au,        /* word; bit 15 (bit 7 of its first byte) */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_X = 0x20u,         /* word */
    OBJ_SPEED_X = 0x2Au,   /* long */
    OBJ_SPEED_Y = 0x2Eu,   /* long */
    OBJ_MOVE_X = 0x40u,    /* long */
    OBJ_FLAGS_49 = 0x49u,  /* bit 7: in play */
    OBJ_FLAGS_DE = 0xDEu,  /* bit 0, bit 4: moved this frame */
    SCROLL_X = 0xFFFFFC22u, /* word */
    SOUND_WAKE_20 = 0x0102u,
    SOUND_WAKE_18 = 0x043Du,
};

static void or8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) | bits)); }
static void clear8(uint32_t addr, uint8_t bits) { sor2_w8(addr, (uint8_t)(sor2_r8(addr) & ~bits)); }
static void set_anim(uint32_t obj, uint16_t bits) {
    sor2_w16(obj + OBJ_ANIM, (uint16_t)((sor2_r16(obj + OBJ_ANIM) & 1u) | bits));
}
/* The X position on the screen, $FFFC22 + X (signed word). */
static int16_t screen_x(uint32_t self) {
    return (int16_t)(uint16_t)(sor2_r16(SCROLL_X) + sor2_r16(self + OBJ_X));
}

/*
 * @routine $01A904
 *
 * Kind $20 waiting: +$40 = X speed +$2A; once $FFFC22 + X is at least
 * $180 (signed) it wakes: +$0A bit 15 cleared, state 2, animation | 0,
 * +$49 bit 7 set, +$DE bit 0 cleared, sound $0102.
 */
void sor2_kind32_wait(uint32_t self) {
    sor2_w32(self + OBJ_MOVE_X, sor2_r32(self + OBJ_SPEED_X));
    if (screen_x(self) < 0x180) return;
    sor2_w16(self + OBJ_0A, (uint16_t)(sor2_r16(self + OBJ_0A) & 0x7FFFu));
    sor2_w16(self + OBJ_STATE, 2u);
    set_anim(self, 0x00u);
    or8(self + OBJ_FLAGS_49, 0x80u);
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    sor2_sound_request(SOUND_WAKE_20);
}

/*
 * @routine $01744A
 *
 * Kind $18 lurking: on the screen ($FFFC22 + X not negative) it waits
 * (+$DE bit 4 set) unless its target ($00F234) is within $40 in X; off
 * the screen's left it springs at once. Springing picks the target again
 * and faces it (bit 0 of D1; 1 with none), clears +$DE bit 0 and bit 15
 * of +$0A, animation | $30, state $2A, X and Y speeds 0, sound $043D.
 * It returns the D3.B the last $00F234 leaves (sor2_target_d3; the sound
 * request keeps D3), which every path runs.
 */
uint8_t sor2_kind24_lurk_d3(uint32_t self) {
    if (screen_x(self) >= 0) {
        const sor2_target_t t = sor2_pick_target(self);
        if (!t.found || t.dx > 0x40u) {
            or8(self + OBJ_FLAGS_DE, 0x10u);
            return sor2_target_d3(t);
        }
    }
    const sor2_target_t t = sor2_pick_target(self);
    const uint16_t right = t.found ? (uint16_t)(t.dirs & 1u) : 1u;
    sor2_w16(self + OBJ_ANIM, (uint16_t)((sor2_r16(self + OBJ_ANIM) & 0xFFFEu) | right));
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    clear8(self + OBJ_0A, 0x80u);
    set_anim(self, 0x30u);
    sor2_w16(self + OBJ_STATE, 0x2Au);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    sor2_sound_request(SOUND_WAKE_18);
    return sor2_target_d3(t);
}

/*
 * @routine $019924
 *
 * Kind $1E lurking: on the screen ($FFFC22 + X not negative) it waits
 * (+$DE bit 4 set) unless its target ($00F234) is within $50 in X; off
 * the screen's left it wakes at once: +$DE bit 0 and bit 15 of +$0A
 * cleared, state $2C, animation | $1E, X and Y speeds 0.
 * It returns the D3.B it leaves: $00F234's when it ran (sor2_target_d3),
 * otherwise `d3`.
 */
uint8_t sor2_kind30_lurk_d3(uint32_t self, uint8_t d3) {
    if (screen_x(self) >= 0) {
        const sor2_target_t t = sor2_pick_target(self);
        d3 = sor2_target_d3(t);
        if (!t.found || t.dx > 0x50u) {
            or8(self + OBJ_FLAGS_DE, 0x10u);
            return d3;
        }
    }
    clear8(self + OBJ_FLAGS_DE, 0x01u);
    clear8(self + OBJ_0A, 0x80u);
    sor2_w16(self + OBJ_STATE, 0x2Cu);
    set_anim(self, 0x1Eu);
    sor2_w32(self + OBJ_SPEED_X, 0u);
    sor2_w32(self + OBJ_SPEED_Y, 0u);
    return d3;
}
