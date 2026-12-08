/*
 * The forward specials of Max, Blaze and Skate (M2.2c-coverage): player
 * state $28 of kinds 0, 4 and 6, which the per-kind state tables ($00ACC0,
 * $00AD38, $00AD74) dispatch to ($00B47A, $00B516) with the player in A2.
 * $00ADC0 (sor2_player_walk.c) sets state $28 when A (D7 bit 6) is pressed
 * with Left or Right held, and state $24 (the special on the spot) with
 * neither; $00ADB0 lets it start only on the ground with health +$80 above
 * 8, and the move costs 8 health when it ends. Kind 2's state $28 (Axel)
 * is $00AF6E (sor2_forward_special_axel.c). The kinds' characters were read
 * from the select screen: the routes research/m2.2a-routes/
 * forward-special-{max,blaze,skate}.txt run only $00B256, $00B148 and
 * $00B3A6 respectively.
 */
#include "sor2_game.h"
SOR2_COLD_CODE

enum {
    OBJ_STATE = 0x00u,     /* word: 2 standing */
    OBJ_ANIM = 0x0Eu,      /* word; bit 0: the facing */
    OBJ_FACING = 0x0Fu,    /* byte: bit 0, the facing */
    OBJ_FRAME = 0x18u,     /* word: the animation frame */
    OBJ_FRAME_END = 0x1Eu, /* byte: bit 0, the animation's last frame was shown */
    OBJ_SPEED_Z = 0x2Eu,   /* long: the height's speed (16.16) */
    OBJ_SPEED_X = 0x40u,   /* long: X speed (16.16); its high word moves */
    OBJ_FLAGS_49 = 0x49u,  /* byte: bit 7 */
    OBJ_FREEZE = 0x4Au,    /* byte: hit-stop frames */
    OBJ_HEIGHT = 0x5Eu,    /* long: the height (negative: in the air) */
    OBJ_HEALTH = 0x80u,    /* word */
    OBJ_FLAG_9E = 0x9Eu,   /* byte */
    BTN_LEFT = 0x0400u,    /* D7: Left held */
    BTN_RIGHT = 0x0800u,   /* D7: Right held */
};

/*
 * The opening the three handlers share: the hit and hold reactions
 * ($00541A, $00552C; taken: nothing more), then the hit-stop +$4A counts
 * down. True when the handler is done.
 */
static bool special_react_or_freeze(uint32_t self) {
    if (sor2_hit_reaction(self)) return true;
    if (sor2_hold_reaction(self)) return true;
    const uint8_t n = sor2_r8(self + OBJ_FREEZE);
    if (n != 0u) {
        sor2_w8(self + OBJ_FREEZE, (uint8_t)(n - 1u));
        return true;
    }
    return false;
}

/*
 * At the animation's last frame (+$1E bit 0) the special ends: height 0,
 * animation 0 with its facing, state 2 (standing), +$9E = 0 and health
 * +$80 less 8. True when it ended.
 */
static bool special_end(uint32_t self) {
    if ((sor2_r8(self + OBJ_FRAME_END) & 1u) == 0u) return false;
    sor2_w32(self + OBJ_HEIGHT, 0u);
    sor2_w16(self + OBJ_ANIM, (uint16_t)(sor2_r16(self + OBJ_ANIM) & 1u));
    sor2_w16(self + OBJ_STATE, 2u);
    sor2_w8(self + OBJ_FLAG_9E, 0u);
    sor2_w16(self + OBJ_HEALTH, (uint16_t)(sor2_r16(self + OBJ_HEALTH) - 8u));
    return true;
}

/*
 * @routine $00B148
 *
 * Blaze's forward special (kind 4, state $28) for `self` (A2): the
 * reactions and hit-stop, the end at the animation's last frame, else the
 * hit test ($004CBE, with the dispatcher's D3.B `d3`). Its callers read
 * no register it leaves.
 */
void sor2_forward_special_blaze(uint32_t self, uint8_t d3) {
    if (special_react_or_freeze(self)) return;
    if (special_end(self)) return;
    sor2_hit_test(self, d3);
}

/*
 * @routine $00B256
 *
 * Max's forward special (kind 0, state $28) for `self` (A2): the
 * reactions and hit-stop, the end at the animation's last frame, else the
 * hit test ($004CBE, with the dispatcher's D3.B `d3`); then up to frame
 * $11 (signed) the X speed's high word +$40 grows by 5 with bit 0 of +$0F
 * set, else shrinks by 5. Its callers read no register it leaves.
 */
void sor2_forward_special_max(uint32_t self, uint8_t d3) {
    if (special_react_or_freeze(self)) return;
    if (special_end(self)) return;
    sor2_hit_test(self, d3);
    if ((int16_t)sor2_r16(self + OBJ_FRAME) > 0x11) return;
    const uint16_t vx = sor2_r16(self + OBJ_SPEED_X);
    sor2_w16(self + OBJ_SPEED_X, (sor2_r8(self + OBJ_FACING) & 1u) != 0u ? (uint16_t)(vx + 5u) : (uint16_t)(vx - 5u));
}

/*
 * @routine $00B3A6
 *
 * Skate's forward special (kind 6, state $28) for `self` (A2), steered
 * by the buttons `buttons` (D7.W, which it keeps across $004CBE): the
 * reactions and hit-stop, the end at the animation's last frame; at frame
 * $0A nothing more. Else the hit test ($004CBE, with the dispatcher's D3.B
 * `d3`), then the height +$5E moves by +$2E, which grows by $8000; while
 * that speed stays negative nothing more. Else bit 7 of +$49 is set; on
 * the ground (height not negative) the height is cleared. In the air the
 * X speed's high word +$40 moves by 4 forward: with bit 0 of +$0F set it
 * grows by 4 (2 with Left held, 6 with Right held, Right winning), else
 * it shrinks by 4 (6 with Left, 2 with Right, Right winning). Its callers
 * read no register it leaves.
 */
void sor2_forward_special_skate(uint32_t self, uint8_t d3, uint16_t buttons) {
    if (special_react_or_freeze(self)) return;
    if (special_end(self)) return;
    if (sor2_r16(self + OBJ_FRAME) == 0x0Au) return;
    sor2_hit_test(self, d3);
    const uint32_t vz = sor2_r32(self + OBJ_SPEED_Z);
    sor2_w32(self + OBJ_HEIGHT, sor2_r32(self + OBJ_HEIGHT) + vz);
    const uint32_t next = vz + 0x8000u;
    sor2_w32(self + OBJ_SPEED_Z, next);
    if ((next & 0x80000000u) != 0u) return;
    sor2_w8(self + OBJ_FLAGS_49, (uint8_t)(sor2_r8(self + OBJ_FLAGS_49) | 0x80u));
    if ((sor2_r32(self + OBJ_HEIGHT) & 0x80000000u) == 0u) {
        sor2_w32(self + OBJ_HEIGHT, 0u);
        return;
    }
    uint16_t step = 4u;
    const uint16_t vx = sor2_r16(self + OBJ_SPEED_X);
    if ((sor2_r8(self + OBJ_FACING) & 1u) != 0u) {
        if ((buttons & BTN_LEFT) != 0u) step = 2u;
        if ((buttons & BTN_RIGHT) != 0u) step = 6u;
        sor2_w16(self + OBJ_SPEED_X, (uint16_t)(vx + step));
    } else {
        if ((buttons & BTN_LEFT) != 0u) step = 6u;
        if ((buttons & BTN_RIGHT) != 0u) step = 2u;
        sor2_w16(self + OBJ_SPEED_X, (uint16_t)(vx - step));
    }
}
