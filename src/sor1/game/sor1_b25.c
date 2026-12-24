/* Batch 25: a player's name, score and the letter it picks in the panel, and states of objects and
 * players that fall. */
#include "sor1_game.h"

/* @routine $005768
 * A player's name, four cells, and score, six digits, in the panel's map. */
void sor1_panel_name(uint32_t player) {
    const bool first = (player & 0xFFFFu) == 0xB800u;
    const uint32_t to = first ? 0xFF600Au : 0xFF603Eu, score = first ? 0xFFFF09u : 0xFFFF11u;
    const uint8_t *name = sor1_data(first ? 0x0057C6u : 0x0057CEu, 4u);
    for (uint32_t i = 0; i < 4u; i++) sor1_w16(to + i * 2u, (uint16_t)(name[i] + 0x07C0u));
    for (uint32_t i = 0; i < 3u; i++) sor1_digits_cells(sor1_r8(score + i), to + 8u + i * 4u, 0x07DBu);
}

/* @routine $0058E0
 * The cell for number +$62 (under 256) of the table at $005904, +$60 bytes into a player's
 * row at $FF6064 or $FF6098 of the panel's map. */
void sor1_panel_letter(uint32_t player) {
    const uint32_t row = (player & 0xFFFFu) == 0xB800u ? 0xFF6064u : 0xFF6098u;
    const uint8_t letter = sor1_data(0x005904u + sor1_r16(player + 0x62u), 1u)[0];
    sor1_w16(row + (uint32_t)(int32_t)(int16_t)sor1_r16(player + 0x60u), (uint16_t)(letter + 0x07C0u));
}

/* @routine $005DEA
 * An object that falls: when it gets below the stage's height in the table at $005E1E,
 * over ground, it is put there, in state 1 with 3 in +$50. */
void sor1_fall_rest(uint32_t object) {
    uint16_t height;
    sor1_w32(object + 0x24u, sor1_r32(object + 0x24u) + 0x9800u);
    sor1_move(object);
    if (sor1_ground_here(object, &height) == 0u) return;
    height = sor1_be16(sor1_data(0x005E1Eu + sor1_r16(0xFFFF02u) * 2u, 2u));
    if (height >= sor1_r16(object + 0x18u)) return;
    sor1_w16(object + 0x18u, height);
    sor1_w8(object + 0x50u, 3u);
    sor1_w8(object + 0x30u, 1u);
}

/* @routine $00211C
 * A player's state in the air: its frames step up to frame 2, and it falls. */
void sor1_state_air_frames(uint32_t player) {
    if (sor1_r8(player + 0x0Au) != 2u) sor1_frame_step(player);
    sor1_gravity(player);
}

/* @routine $007312
 * An object that moves back in depth, slower each frame, until its depth is under $30: then it goes to
 * state 7, with $A in +$50 and bit 2 of +1 clear. */
void sor1_to_depth_30(uint32_t object) {
    sor1_w32(object + 0x20u, sor1_r32(object + 0x20u) + 0x1000u);
    sor1_move(object);
    if (sor1_r16(object + 0x14u) >= 0x30u) return;
    sor1_w8(object + 0x30u, 7u);
    sor1_w8(object + 0x50u, 0x0Au);
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu);
}

/* @routine $007356
 * An object that moves down to depth $58: there it goes to state 4, with bit 2 of +1
 * clear. */
void sor1_to_depth_58(uint32_t object) {
    sor1_move(object);
    if (sor1_r16(object + 0x14u) < 0x58u) return;
    sor1_w8(object + 0x30u, 4u);
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFBu);
}

/* @routine $0109EA
 * Take all of player 2's strength. */
void sor1_second_strength_off(void) { sor1_strength_add(0xFFB880u, 0xFFB0u); }

/* @routine $018A50
 * sor1_lines_send() for one line. Returns the rest of the list (A4). */
uint32_t sor1_line_send(uint32_t list) { return sor1_lines_send(list, 0u); }
