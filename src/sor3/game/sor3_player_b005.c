/* Pieces of the player's states. +$00 is the state, +$0E the frame (bit 0: looks right), +$1E
 * bit 0: the frames have run through; +$40 and +$44 the place, +$3C the height, +$50 and +$54
 * the speeds, +$58 flags. */
#include "sor3_b005.h"

enum { PLAYER_1 = 0xFFDF00, PLAYER_2 = 0xFFE000, CAMERA_X = 0xFFF710, SCROLL = 0xFFF70C };
enum { MOST = 3 << 16, START = 0x80 }; /* the scroll of a frame; the pad's bit */

static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }
static bool looks_right(uint32_t object) { return (sor3_r8(object + 0x0Fu) & 1u) != 0u; }
static bool is_first(uint32_t object) { return (object & 0xFFFFu) == (PLAYER_1 & 0xFFFF); }
static void add16(uint32_t at, uint16_t n) { sor3_w16(at, (uint16_t)(sor3_r16(at) + n)); }

/* Per stage a longword. */
SOR3_ADDR(k_clear_bonus, 0x0053C4, 0x00629A, 0x0053C4);

/* @routine $00538C
 * The stage's bonus (+$4C) for the player who has more in +$CC; for both if they have alike. */
void sor3_clear_bonus(void) {
    const uint16_t stage = (uint16_t)(sor3_r16(0xFFFB04) << 2);
    const uint32_t at = SOR3_ED(k_clear_bonus) + (uint32_t)(int32_t)(int16_t)stage;
    const uint32_t bonus = sor3_be32(sor3_data(at, 4u));
    sor3_w32(PLAYER_1 + 0x4Cu, bonus);
    sor3_w32(PLAYER_2 + 0x4Cu, bonus);
    const uint16_t first = sor3_r16(PLAYER_1 + 0xCCu), second = sor3_r16(PLAYER_2 + 0xCCu);
    if (first < second) sor3_w32(PLAYER_1 + 0x4Cu, 0u);
    if (first > second) sor3_w32(PLAYER_2 + 0x4Cu, 0u);
}

/* The pads' low three bits of either byte, each one place on. */
static uint16_t turned(uint16_t buttons) {
    return (uint16_t)((buttons >> 1 & 0x0303u) | (buttons & 0x0101u) << 2);
}

/* @routine JP $008AB0
 * The buttons A, B and C by the setting $FFFB18: each choice turns them one place further. */
uint32_t sor3_jp_pad_turn(uint32_t pads) {
    if ((pads & 0x2000u) == 0u) return pads;
    uint16_t buttons = pads & 0x0707u;
    uint16_t choice = sor3_r16(0xFFFB18);
    if (choice >= 12u) choice = (uint16_t)(choice - 12u);
    else if (choice >= 6u) choice = (uint16_t)(choice - 6u);
    choice &= 6u;
    if (choice != 0u) {
        buttons = turned(buttons);
        if (choice != 2u) buttons = turned(buttons);
    }
    return (pads & 0xFFFFF8F8u) | buttons;
}

/* For each of six choices the bits that the buttons C, B and A become. */
SOR3_ADDR_ALL(k_pad_choices, 0x007DC8);

/* @routine $007D32
 * The buttons by the setting $FFFB16, unless the pad has six. */
uint32_t sor3_pad_choice(uint32_t object, uint32_t pads) {
    if (sor3_r8(is_first(object) ? 0xFFFF32 : 0xFFFF33) != 0u || (pads & 0x2000u) == 0u) return pads;
    const uint32_t choice = (sor3_r16(0xFFFB16) >> 1) % 6u;
    const uint8_t *const bits = sor3_data(k_pad_choices + 3u * choice, 3u);
    uint32_t buttons = 0u;
    for (uint32_t i = 0u; i < 3u; i++) {
        if ((pads & 0x0004u >> i) != 0u) buttons |= 1u << bits[i];
        if ((pads & 0x0400u >> i) != 0u) buttons |= 0x100u << bits[i];
    }
    return (pads & 0xFFFFF8F8u) | buttons;
}

/* @routine $00951C */
void sor3_player_951c(uint32_t object) {
    clear_bits(object + 0x58u, 0x80u);
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) {
        set_bits(object + 0x58u, 0x80u);
        sor3_w32(object + 0x38u, 0u);
        sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) ^ 1u);
        sor3_w16(object, 2u);
        return;
    }
    const uint16_t step = sor3_r16(object + 0x18u);
    if (step == 1u) {
        const uint8_t once = sor3_r8(object + 0x68u);
        sor3_w8(object + 0x68u, once | 1u);
        if ((once & 1u) == 0u) add16(object + 0x16u, 8u);
    } else if (step == 2u && sor3_r16(object + 0x16u) == 1u) {
        sor3_w32(object + 0x3Cu, 0u);
        add16(object + 0x50u, looks_right(object) ? 0x10u : 0xFFF0u);
    }
}

/* @routine $009C06
 * End what a player was in the middle of. */
void sor3_player_free(uint32_t object) {
    sor3_w16(object + 0x6Au, 0u);
    sor3_w8(object + 0x58u, (sor3_r8(object + 0x58u) & 0xCFu) | 0x80u);
    sor3_w16(object + 0x3Cu, 0u);
    clear_bits(object + 0x6Fu, 4u);
    clear_bits(object + 0x89u, 1u);
}

/* @routine $009BCC
 * The same, and stand. */
void sor3_player_stand(uint32_t object) {
    sor3_player_free(object);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
    sor3_w16(object, 2u);
}

/* @routine $00C8D2
 * Stand when the frames have run through. */
void sor3_player_c8d2(uint32_t object) {
    clear_bits(object + 0x58u, 0x80u);
    if ((sor3_r8(object + 0x1Eu) & 1u) == 0u) return;
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w8(object + 0x58u, (sor3_r8(object + 0x58u) & 0xDFu) | 0x80u);
    sor3_w16(object + 0x6Au, 0u);
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) & 1u);
    sor3_w16(object, 2u);
}

/* @routine $00CAB0
 * The first free one of the six slots from $FFE700 on, or 0. */
uint32_t sor3_slot_cab0(void) {
    for (uint32_t slot = 0xFFFFE700u; slot < 0xFFFFEA00u; slot += 0x80u) {
        if (sor3_r16(slot) == 0u) return slot;
    }
    return 0u;
}

/* For each step two bytes, the speeds along and into the screen; the first is negative at the end. */
SOR3_ADDR(k_speeds_d8aa, 0x00D8E0, 0x00D610, 0x00D8E0);

/* @routine $00D8AA
 * In the frame $47 gain speed by a list. */
void sor3_player_d8aa(uint32_t object) {
    if (sor3_r16(object + 0x0Eu) >> 1 != 0x47u) return;
    const uint32_t step = (uint32_t)(int32_t)(int16_t)sor3_r16(object + 0xC2u);
    const uint8_t *const gain = sor3_data(SOR3_ED(k_speeds_d8aa) + step, 2u);
    const int8_t along = (int8_t)gain[0];
    if (along < 0) return;
    add16(object + 0x50u, (uint16_t)(looks_right(object) ? along : -along));
    add16(object + 0x54u, (uint16_t)(int8_t)gain[1]);
    add16(object + 0xC2u, 2u);
}

/* @routine $00DE6C */
void sor3_player_de6c(uint32_t object) { sor3_w16(is_first(object) ? 0xFFF616 : 0xFFF618, 0u); }

static bool in_play(uint32_t player) {
    const uint16_t state = sor3_r16(player);
    return state >= 2u && state < 0x5Au;
}

static uint32_t on_screen(uint32_t player) { return sor3_r32(player + 2u) - sor3_r32(CAMERA_X); }

/* Move the picture, at most 3 dots. */
static void scroll(uint32_t by) {
    if ((int32_t)by < -MOST) by = 0u - MOST;
    else if ((int32_t)by > MOST) by = MOST;
    sor3_w32(SCROLL, sor3_r32(SCROLL) + by);
}

/* One player may go from $90 to $B0. */
static void follow(uint32_t player) {
    const uint32_t x = on_screen(player);
    if (x < 0x900000u) scroll(x - 0x900000u);
    else if (x >= 0xB00000u) scroll(x - 0xB00000u);
}

/* @routine $00DF2E
 * The picture follows the players who are in play. */
void sor3_scroll_follow(void) {
    if (!in_play(PLAYER_1)) {
        if (in_play(PLAYER_2)) follow(PLAYER_2);
        return;
    }
    if (!in_play(PLAYER_2)) {
        follow(PLAYER_1);
        return;
    }
    const uint32_t first = on_screen(PLAYER_1), second = on_screen(PLAYER_2);
    const uint32_t right = first > second ? first : second, left = first > second ? second : first;
    if (right >= 0xB00000u) {
        const uint32_t ahead = right - 0xB00000u, behind = left - 0x900000u;
        if (left >= 0x900000u) scroll(ahead < behind ? ahead : behind);
    } else if (left < 0x900000u) {
        /* If the left one is not as far out the original runs on into the way for player 2 alone. */
        if ((int32_t)(right - 0xB00000u) >= (int32_t)(left - 0x900000u)) scroll(right - 0xB00000u);
        else follow(PLAYER_2);
    }
}

/* @routine $00E07E
 * Nothing. */
void sor3_stage_e07e(void) {}

/* @routine $00E080
 * In a place of stage 5 (from 0) a player loses life, one each 23 frames. */
void sor3_player_e080(uint32_t object) {
    if (sor3_r32(0xFFFB02) != 5u || sor3_r8(0xFF881A) != 4u || sor3_r16(object + 0x5Cu) != 0u) return;
    if ((sor3_r8(object + 0x58u) & 0x80u) == 0u) return;
    const uint8_t begun = sor3_r8(object + 0xFAu);
    sor3_w8(object + 0xFAu, begun | 1u);
    if ((begun & 1u) == 0u) sor3_w8(object + 0xFBu, 23u);
    if (sor3_r16(object) >= 0x58u) return;
    const uint8_t left = (uint8_t)(sor3_r8(object + 0xFBu) - 1u);
    sor3_w8(object + 0xFBu, left);
    if (left != 0u) return;
    sor3_w16(object + 0xFAu, 0u);
    const int8_t life = (int8_t)sor3_r8(object + 0x6Cu);
    sor3_w8(object + 0x6Cu, (uint8_t)(life - 1));
    if (life <= 1) set_bits(object + 0x58u, 4u);
}

/* @routine $00E0D0
 * In another part of stage 5 a player who is high enough gets caught. */
void sor3_player_e0d0(uint32_t object) {
    if (sor3_r32(0xFFFB02) != (2u << 16 | 5u) || (int16_t)sor3_r16(object + 0x3Cu) >= -0x20) return;
    if (sor3_r16(object + 0x5Cu) != 0u || (sor3_r8(object + 0x58u) & 0x80u) == 0u) return;
    sor3_w16(object + 0x36u, 4u);
    sor3_w16(object + 0x60u, (uint16_t)object);
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x1Au);
    sor3_w8(object + 0xCBu, 1u);
    sor3_w8(object + 0x58u, (sor3_r8(object + 0x58u) & 0xFEu) | 0x44u | (looks_right(object) ? 1u : 0u));
}

/* @routine $00E3B0
 * @routine JP $00F1DA
 * A player whom the game itself leads (+$FD): wait, then press the pad for him until he is at
 * his place. */
uint32_t sor3_player_walk_off(uint32_t object, uint32_t pads) {
    if (sor3_r8(object + 0xFDu) == 0u) return pads;
    if (sor3_edition != SOR3_JP) sor3_w8(is_first(object) ? 0xFFFF32 : 0xFFFF33, 0u);
    sor3_w16(object + 0x5Cu, 2u);
    pads &= START << 8 | START;
    const uint8_t step = sor3_r8(object + 0xFDu);
    if ((step & 4u) != 0u) return pads;
    if ((step & 2u) == 0u) {
        const uint16_t left = (uint16_t)(sor3_r16(object + 0xFEu) - 1u);
        sor3_w16(object + 0xFEu, left);
        if (left == 0u) set_bits(object + 0xFDu, 2u);
        return pads;
    }
    if (sor3_r16(object + 0x40u) <= (is_first(object) ? 0x210u : 0x1B0u)) pads |= 0x0808u;
    if (sor3_r16(object + 0x44u) < 0xD0u) return pads | 0x0200u;
    if ((pads & 8u) != 0u) return pads;
    set_bits(object + 0xFDu, 4u);
    if (is_first(object)) sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) ^ 1u);
    return pads;
}
