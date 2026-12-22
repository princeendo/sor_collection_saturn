/* Batch 5: throws and holds, the score panel's digits, the players' pads and flags,
 * the pattern queue, and where an object is on the screen. */
#include "sor1_game.h"

static uint32_t word_offset(uint32_t at) { return (uint32_t)(int16_t)sor1_be16(sor1_data(at, 2u)); }
static uint16_t signed_byte(uint32_t at) { return (uint16_t)(int16_t)(int8_t)sor1_data(at, 1u)[0]; }

/* $00479C's first half: `player` held or thrown by the player `partner`. */
static void held_by_player(uint32_t player, uint32_t partner) {
    const uint16_t anim = sor1_r16(player + 8u);
    uint32_t kind = 0x30u;
    if ((sor1_r8(player + 0x30u) & 0xFEu) != 0x84u) {
        if (anim < 0x70u) return;
        if ((uint8_t)anim == sor1_r8(player + 0x48u) && sor1_r8(player + 0xAu) == sor1_r8(player + 0x47u)) return;
        kind = anim & 0xFCu;
        if (kind == 0x9Cu && (sor1_r8(player + 0x59u) & 0x40u) != 0u) kind = 0xA8u;
        if (kind == 0x7Cu && sor1_r8(player + 0x4Au) == 0u) kind = 0xA4u;
        kind -= 0x70u;
    }
    const uint32_t places = 0x004884u;
    const uint16_t place = sor1_be16(sor1_data(places + (kind >> 1), 2u));
    if ((place & 0x8000u) == 0u) return;
    uint32_t at = places + (place & 0x7FFEu);
    const uint8_t of = sor1_data(at + sor1_r8(player + 0x50u), 1u)[0];
    at += sor1_data(at + (uint8_t)(of + sor1_r8(partner + 0x50u)), 1u)[0];
    at += sor1_r8(player + 0xAu) * 2u;
    uint16_t x = signed_byte(at);
    if ((sor1_r8(player + 0x30u) & 1u) != 0u) x = (uint16_t)(0u - x);
    x = (uint16_t)(x + sor1_r16(partner + 0x10u));
    if ((place & 1u) != 0u) { /* the partner moves instead */
        sor1_w16(partner + 0x10u, (uint16_t)(sor1_r16(partner + 0x10u) - (uint16_t)(x - sor1_r16(player + 0x10u))));
    } else {
        sor1_w16(player + 0x10u, x);
    }
    sor1_w16(player + 0x18u, (uint16_t)(signed_byte(at + 1u) + sor1_r16(partner + 0x18u)));
    if (anim < 0x78u) sor1_w16(player + 0x14u, sor1_r16(partner + 0x14u));
}

/* $00479C's second half ($004A5A): `player` held by the enemy `partner`. */
static void held_by_enemy(uint32_t player, uint32_t partner) {
    const uint16_t anim = sor1_r16(player + 8u), type = sor1_r8(partner);
    if (anim < 0x70u) return;
    uint32_t kind = anim - 0x70u;
    if ((uint8_t)kind == sor1_r8(player + 0x48u) && sor1_r8(player + 0xAu) == sor1_r8(player + 0x47u)) return;
    kind &= 0xFFFCu;
    if ((kind & 0xFFu) == 0x0Cu && sor1_r8(player + 0x4Au) != 0u) kind = 0x30u;
    if (type >= 0x5Bu) return; /* $59 and $5A have no entry in the table either */
    const uint32_t places = type >= 0x55u ? sor1_be32(sor1_data(0x004B22u + (type - 0x55u) * 4u, 4u))
                            : type < 0x30u ? 0x004C3Eu
                            : type == 0x30u || type == 0x33u ? 0x004BE6u
                                                             : 0x004C12u;
    const uint16_t place = sor1_be16(sor1_data(places + (kind >> 1), 2u));
    if ((place & 0x8000u) == 0u) return;
    uint32_t at = places + (place & 0x7FFFu);
    at += sor1_data(at + sor1_r8(player + 0x50u), 1u)[0];
    at += sor1_r8(player + 0xAu) * 2u;
    uint16_t x = signed_byte(at);
    if ((sor1_r8(player + 9u) & 2u) != 0u) x = (uint16_t)(0u - x);
    sor1_w16(player + 0x10u, (uint16_t)(sor1_r16(partner + 0x10u) + x));
    sor1_w16(player + 0x18u, (uint16_t)(sor1_r16(partner + 0x18u) + signed_byte(at + 1u)));
    sor1_w16(player + 0x14u, sor1_r16(partner + 0x14u));
}

/* @routine $00479C
 * Place a held or thrown player beside the partner (+$4C), as the current frame of
 * the animation says. */
void sor1_held_place(uint32_t player) {
    const uint32_t partner = 0xFF0000u | sor1_r16(player + 0x4Cu);
    if (sor1_r8(partner) == 1u) held_by_player(player, partner);
    else held_by_enemy(player, partner);
}

/* @routine $004D1E
 * Cells from bytes: `from` holds the last index and a word to add to each byte, then
 * the bytes. Returns the address after the last cell (A2); the original leaves the
 * added word in D1. */
uint32_t sor1_panel_cells(uint32_t from, uint32_t to) {
    const uint32_t count = sor1_be16(sor1_data(from, 2u)) + 1u;
    const uint16_t add = sor1_be16(sor1_data(from + 2u, 2u));
    const uint8_t *cell = sor1_data(from + 4u, count);
    for (uint32_t i = 0; i < count; i++) sor1_w16(to + i * 2u, (uint16_t)(add + cell[i]));
    return to + count * 2u;
}

/* One digit of the panel, a cell above another; more than 9 shows as 9. */
static void panel_digit(uint32_t at, uint8_t digit) {
    const uint16_t cell = (uint16_t)(0x06C0u + (digit < 0x10u ? digit : 9u) * 2u);
    sor1_w16(at, cell);
    sor1_w16(at + 0x50u, (uint16_t)(cell + 1u));
}

/* @routine $004E14
 * A player's lives and special attacks in the panel. */
void sor1_panel_counts(uint32_t player) {
    if ((player & 0xFFFFu) == 0xB800u) {
        panel_digit(0xFF6020u, sor1_r8(0xFFFF20u));
        panel_digit(0xFF602Au, sor1_r8(0xFFFF21u));
    } else {
        panel_digit(0xFF6054u, sor1_r8(0xFFFF23u));
        panel_digit(0xFF603Au, sor1_r8(0xFFFF24u));
    }
}

/* @routine $004F4C
 * Count +$49 down while bit 1 of +$4B is set; at 0, clear the bit. */
void sor1_flag_expire(uint32_t player) {
    const uint8_t on = sor1_r8(player + 0x4Bu);
    if ((on & 2u) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(player + 0x49u) - 1u);
    sor1_w8(player + 0x49u, left);
    if (left == 0u) sor1_w8(player + 0x4Bu, on & 0xFDu);
}

/* @routine $004F62
 * Set bit 1 of +$4B, for $30 frames if it was clear. */
void sor1_flag_start(uint32_t player) {
    const uint8_t on = sor1_r8(player + 0x4Bu);
    sor1_w8(player + 0x4Bu, on | 2u);
    if ((on & 2u) == 0u) sor1_w8(player + 0x49u, 0x30u);
}

/* @routine $004F72
 * What the player's state (+$30) keeps, from the table at $004FC4: high digit 0
 * clears bit 1 of +$59; low digit 0 lets the partner (+$4C) go, else it says which of
 * the two is drawn behind (bit 7 of +1). */
void sor1_state_partner(uint32_t player) {
    const uint8_t keep = sor1_data(0x004FC4u + (sor1_r8(player + 0x30u) >> 1), 1u)[0];
    if ((keep & 0xF0u) == 0u) sor1_w8(player + 0x59u, sor1_r8(player + 0x59u) & 0xFDu);
    const uint32_t order = keep & 0x0Fu;
    if (order == 0u) {
        sor1_w16(player + 0x4Cu, 0u);
        return;
    }
    if (sor1_r16(player + 0x4Cu) == 0u) return;
    const uint32_t partner = 0xFF0000u | sor1_r16(player + 0x4Cu);
    const bool is_player = sor1_r8(partner) == 1u;
    if (is_player && order != 2u) return;
    const uint32_t behind = !is_player && order == 1u ? partner : player;
    sor1_w8(behind + 1u, sor1_r8(behind + 1u) | 0x80u);
}

/* @routine $00568A
 * A player's buttons (+$54) from the pad, with A, B and C moved round by the option
 * at $FFFFC8 unless $FFFF2A is set. */
void sor1_player_buttons(uint32_t player) {
    const uint32_t pad = (player & 0xFFFFu) == 0xB800u ? 0xFFFC04u : 0xFFFC08u;
    uint16_t buttons = (sor1_r16(player + 0x54u) & 0xF0F0u) | sor1_r16(pad);
    const uint16_t option = sor1_r16(0xFFFFC8u);
    if (sor1_r8(0xFFFF2Au) == 0u && option != 0u) {
        const uint16_t abc = buttons & 0x7070u;
        uint16_t moved;
        if ((option & 0xFFu) == 1u) moved = (uint16_t)((abc << 1 & 0x7070u) | (abc << 1 & 0x8080u) >> 3);
        else moved = (uint16_t)((abc >> 1 & 0x7070u) | (abc >> 1 & 0x0808u) << 3);
        buttons = (uint16_t)((buttons & 0x8F0Fu) | moved);
    }
    sor1_w16(player + 0x54u, buttons);
}

/* @routine $008454
 * Add the pattern list `list` of the table at $008672 to the queue at $FFDCD0: each
 * entry a stream and the VRAM address it goes to. */
void sor1_patterns_add(uint16_t list) {
    const uint32_t table = 0x008672u;
    uint32_t from = table + word_offset(table + (uint32_t)(int16_t)(uint16_t)(list * 2u));
    uint32_t to = 0xFFDCD0u;
    while (sor1_r32(to) != 0u) to += 6u;
    const uint16_t last = sor1_be16(sor1_data(from, 2u));
    if ((last & 0x8000u) != 0u) return;
    from += 2u;
    for (uint32_t i = 0; i <= last; i++, from += 6u, to += 6u) {
        const uint8_t *entry = sor1_data(from, 6u);
        sor1_w32(to, sor1_be32(entry));
        sor1_w16(to + 4u, sor1_be16(entry + 4));
    }
}

/* @routine $0097E6
 * Whether an object's screen X (+$28) is within 16 pixels of the screen (D0, Z
 * clear). */
bool sor1_near_screen(uint32_t object) {
    const uint16_t x = sor1_r16(object + 0x28u);
    return x >= 0x70u && x < 0x1D0u;
}

/* @routine $00A56C
 * An object's place on the screen (+$28, +$2C) from its X, depth and height and the
 * camera; one with bit 1 of +1 set keeps its own. */
void sor1_screen_place(uint32_t object) {
    if ((sor1_r8(object + 1u) & 2u) != 0u) return;
    const uint16_t half = (uint16_t)((int16_t)sor1_r16(object + 0x14u) >> 1);
    sor1_w16(object + 0x28u, (uint16_t)(sor1_r16(object + 0x10u) + 0x80u - sor1_r16(0xFFE002u)));
    sor1_w16(object + 0x2Cu, (uint16_t)(half + sor1_r16(object + 0x18u) + 0x80u - sor1_r16(0xFFE00Eu)));
}
