/* Batch 10: tiles and palettes, animation steps, movement, the players' boxes and
 * hits, and the panel's score and strength. */
#include "sor1_game.h"

/* @routine $0104B6
 * Two tiles to the VDP data port; callers go on from A1. */
uint32_t sor1_tile_send2(uint32_t tile) { return sor1_tile_send(sor1_tile_send(tile)); }

/* @routine $010538
 * Colours at `src` into the full palette, $FFF480, that a fade goes up to. Callers read
 * nothing back. */
void sor1_palette_full(uint32_t src) { (void)sor1_palette_words(src, 0xFFF480u); }

/* @routine $00B19A
 * Give an object the table `animations` (+4) and the first tile `tile` (+$E), and start
 * animation `offset`. */
void sor1_animation_set(uint32_t object, uint32_t animations, uint16_t offset, uint16_t tile) {
    sor1_w32(object + 4u, animations);
    sor1_w16(object + 0x0Eu, tile);
    sor1_animation_start(object, animations, offset);
}

/* @routine $0105CC
 * One step of the fade from black of all 64 colours. Callers test the count. */
uint16_t sor1_fade_in_all(void) { return sor1_fade_in(63u); }

/* @routine $0043AA
 * In play ($FFFF00 from $14 to $17) and with $FFFA1A clear, keep both players on the
 * street. */
void sor1_players_edges(void) {
    const uint16_t mode = sor1_r16(0xFFFF00u);
    if (mode < 0x14u || mode >= 0x18u || sor1_r8(0xFFFA1Au) != 0u) return;
    sor1_player_edges(0xFFB800u, 0x0045D4u);
    sor1_player_edges(0xFFB880u, 0x0045D4u);
}

/* @routine $0039E8
 * Count a player's frame time (+$D) down; at 0 go to the next frame (+$A), after the
 * last to the first, and have its cells sent (+$51). */
void sor1_frame_step(uint32_t player) {
    const uint8_t left = (uint8_t)(sor1_r8(player + 0x0Du) - 1u);
    sor1_w8(player + 0x0Du, left);
    if (left != 0u) return;
    sor1_w8(player + 0x51u, 1u);
    const uint32_t animations = sor1_r32(player + 4u);
    const uint8_t *offset = sor1_data(animations + (uint32_t)(int16_t)sor1_r16(player + 8u), 2u);
    const uint8_t frames = sor1_data(animations + (uint32_t)(int16_t)sor1_be16(offset), 1u)[0];
    const uint8_t frame = (uint8_t)(sor1_r8(player + 0x0Au) + 1u);
    sor1_w8(player + 0x0Au, frame < frames ? frame : 0u);
    sor1_frame_time(player);
}

/* @routine $0038AE
 * Gravity on the way up (sor1_gravity()), $0.88 on the way down. */
void sor1_gravity_slow_fall(uint32_t object) {
    const uint32_t speed = sor1_r32(object + 0x24u);
    if ((speed & 0x80000000u) != 0u) {
        sor1_gravity(object);
    } else {
        sor1_w32(object + 0x24u, speed + 0x8800u);
    }
}

/* @routine $00B20E
 * Move an object by its three speeds. */
void sor1_move(uint32_t object) {
    sor1_w32(object + 0x10u, sor1_r32(object + 0x10u) + sor1_r32(object + 0x1Cu));
    sor1_w32(object + 0x14u, sor1_r32(object + 0x14u) + sor1_r32(object + 0x20u));
    sor1_move_height(object);
}

/* @routine $0035D0
 * A jump to $00B1A2, for the players' states. */
void sor1_state_animation(uint32_t player, uint32_t animations, uint16_t offset) {
    sor1_animation_start(player, animations, offset);
}

/* @routine $003C92
 * Stop a player whose next 8 pixels (the way it goes, 8 up) are not free: back to
 * the place held at ($FFFB56) if the ground there is at height 0, else back by one step. */
void sor1_wall_stop(uint32_t player) {
    uint16_t height;
    const uint16_t ahead = (sor1_r16(player + 0x1Cu) & 0x8000u) != 0u ? 0xFFF8u : 8u;
    if (sor1_ground(player, ahead, 0u, 0xFFF8u, &height) == 0u) return;
    if (height == 0u) {
        const uint32_t held = 0xFF0000u + sor1_r16(0xFFFB56u);
        sor1_w32(player + 0x10u, sor1_r32(held));
        sor1_w32(player + 0x14u, sor1_r32(held + 4u));
    } else {
        sor1_w32(player + 0x10u, sor1_r32(player + 0x10u) - sor1_r32(player + 0x1Cu));
        sor1_w32(player + 0x14u, sor1_r32(player + 0x14u) - sor1_r32(player + 0x20u));
    }
    sor1_w32(player + 0x1Cu, 0u);
    sor1_w32(player + 0x20u, 0u);
}

/* @routine $004140
 * A player's two boxes, from its frame's +2 (the blow, at +$64) and +3 (the body, at
 * +$70). Without one, a box of a single point: 0, and for the blow and a body that bit 1
 * of +$4B takes away, $10 for player 2. */
void sor1_player_boxes(uint32_t player) {
    const uint32_t boxes = 0x01ABA8u, depths = 0x01AB8Eu;
    const uint32_t none = (player & 0xFFFFu) == 0xB800u ? 0u : 0x00100010u;
    const uint8_t blow = sor1_r8(player + 2u), body = sor1_r8(player + 3u);
    if (blow != 0u) {
        sor1_box(player, player + 0x64u, boxes, depths, blow);
    } else {
        (void)sor1_fill12(player + 0x64u, none);
    }
    if ((sor1_r8(player + 0x4Bu) & 2u) != 0u) {
        (void)sor1_fill12(player + 0x70u, none);
    } else if (body != 0u) {
        sor1_box(player, player + 0x70u, boxes, depths, body);
    } else {
        (void)sor1_fill12(player + 0x70u, 0u);
    }
}

/* @routine $004650
 * When a player's blow has hit (+$7C is 2), make an object of type $49 at the player,
 * moved by the move's pair of bytes in the table at $004710; its +$50 is the blow's
 * digit. Not when the other (+$7E) is behind a player who faces right. For one who
 * faces left the original compares its X with the move's offset, not with the other's X;
 * offset $12 is not tested. */
void sor1_blow_mark(uint32_t player) {
    if (sor1_r8(player + 0x7Cu) != 2u) return;
    uint32_t mark;
    if (!sor1_free_d100(&mark)) return;
    const uint32_t move = sor1_r16(player + 8u) >> 1 & 0xFFFEu;
    const bool left = (sor1_r8(player + 9u) & 2u) != 0u;
    if ((move & 0xFFu) != 0x12u) {
        const uint16_t x = sor1_r16(player + 0x10u);
        if (left ? x < move : sor1_r16(0xFF0000u + sor1_r16(player + 0x7Eu) + 0x10u) < x) return;
    }
    const uint32_t who = sor1_r8(player + 0x50u);
    const uint32_t blows = 0x00423Cu + (uint32_t)(int16_t)sor1_be16(sor1_data(0x00423Cu + move, 2u));
    const uint8_t row = (uint8_t)(sor1_data(blows + who, 1u)[0] + sor1_r8(player + 0x0Au));
    sor1_w8(mark + 0x50u, sor1_data(blows + 3u + row, 1u)[0] >> 4);
    sor1_w8(mark, 0x49u);
    sor1_w16(mark + 0x10u, sor1_r16(player + 0x10u));
    sor1_w16(mark + 0x14u, sor1_r16(player + 0x14u));
    sor1_w16(mark + 0x18u, sor1_r16(player + 0x18u));
    sor1_w8(mark + 1u, sor1_r8(mark + 1u) | (sor1_r8(player + 1u) & 0x10u));
    const uint16_t places = sor1_be16(sor1_data(0x004710u + move, 2u));
    if ((places & 0x8000u) == 0u) return;
    const uint8_t *place = sor1_data(0x004710u + (places & 0x7FFFu) + who * 2u, 2u);
    const int32_t dx = left ? -(int8_t)place[0] : (int8_t)place[0];
    sor1_w16(mark + 0x10u, (uint16_t)(sor1_r16(mark + 0x10u) + dx));
    sor1_w16(mark + 0x18u, (uint16_t)(sor1_r16(mark + 0x18u) + (int8_t)place[1]));
}

/* @routine $004D60
 * A player's score, three BCD bytes at $FFFF09 or $FFFF11, in the panel's map; its last
 * digit is made 0. At the next score of the table at $004DEC
 * (number $FFFF26 or $FFFF27) one more life. */
void sor1_panel_score(uint32_t player) {
    const bool first = (player & 0xFFFFu) == 0xB800u;
    const uint32_t score = first ? 0xFFFF08u : 0xFFFF10u, extra = first ? 0xFFFF26u : 0xFFFF27u;
    const uint8_t given = sor1_r8(extra);
    sor1_w32(score, sor1_r32(score) & 0xFFFFFFF0u);
    if (sor1_r32(score) >= sor1_be32(sor1_data(0x004DECu + given * 4u, 4u))) {
        sor1_w8(extra, (uint8_t)(given + 1u));
        sor1_sound_queue(0xBEu);
        sor1_decimal_add(first ? 0xFFFF21u : 0xFFFF24u, 0u);
        sor1_panel_counts(player);
    }
    uint32_t cell = first ? 0xFF6012u : 0xFF6046u;
    for (uint32_t i = 1; i <= 3u; i++, cell += 4u) {
        const uint8_t digits = sor1_r8(score + i);
        sor1_w16(cell, (uint16_t)(0x07DBu + (digits >> 4)));
        sor1_w16(cell + 2u, (uint16_t)(0x07DBu + (digits & 0x0Fu)));
    }
}

/* @routine $004E6C
 * Add `amount` to a player's strength (+$32, 0 to $50) and show it in the panel's map: ten
 * cells of 8 units from the row at $004ED8 or $004F02, and, for the cell that is partly
 * full, the address of its tile's source at $FFFC0C or $FFFC10. */
void sor1_strength_add(uint32_t player, uint16_t amount) {
    const bool first = (player & 0xFFFFu) == 0xB800u;
    uint16_t strength = (uint16_t)(sor1_r16(player + 0x32u) + amount);
    if ((strength & 0x8000u) != 0u) strength = 0u;
    if (strength > 0x50u) strength = 0x50u;
    sor1_w16(player + 0x32u, strength);
    const uint32_t from = (first ? 0x004ED8u : 0x004F02u) + (10u - (strength >> 3)) * 2u;
    const uint32_t to = first ? 0xFF605Au : 0xFF608Eu;
    sor1_copy16(from, to);
    sor1_w32(to + 16u, sor1_be32(sor1_data(from + 16u, 4u)));
    sor1_w32(first ? 0xFFFC0Cu : 0xFFFC10u, 0x004F2Cu + (strength & 7u) * 4u);
}
