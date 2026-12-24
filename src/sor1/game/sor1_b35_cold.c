/* Batch 35, cold: the player select screen's start, its characters and its marks. */
#include "sor1_game.h"
SOR1_COLD_CODE

static bool first(uint32_t player) { return (player & 0xFFFFu) == 0xB800u; }

/* @routine $001546
 * $FFFA09 by $FFFC0A: 3 when it was 1 and $FFFC0A is clear, 1 when it was not 1 and
 * $FFFC0A is set. */
void sor1_title_choice(void) {
    const bool one = sor1_r8(0xFFFA09u) == 1u, set = sor1_r8(0xFFFC0Au) != 0u;
    if (one != set) sor1_w8(0xFFFA09u, one ? 3u : 1u);
}

/* @routine $001634
 * Start the player select screen: clear the work RAM to $FFFD00, 300 frames ($FFF900), a
 * mark (type 6) for each player, the three characters (type 7), and their tiles. */
void sor1_select_start(void) {
    for (uint32_t at = 0xFF0000u; at < 0xFFFD00u; at += 0x80u) sor1_object_clear(at);
    sor1_w16(0xFFF900u, 0x012Cu);
    sor1_w16(0xFFFF06u, 1u);
    sor1_w16(0xFFFB0Cu, 0x0040u);
    sor1_palette_full(0x071F30u);
    sor1_w8(0xFFB800u, 6u);
    sor1_w16(0xFFB810u, 0x0020u);
    const bool both = sor1_r8(0xFFFF18u) == 3u;
    if (both) {
        sor1_w8(0xFFB880u, 6u);
        sor1_w16(0xFFB8D8u, 2u);
        sor1_w16(0xFFB890u, 0x00E0u);
    }
    sor1_palette_full(both ? 0x001706u : 0x001708u);
    for (uint32_t i = 0; i < 3u; i++) {
        sor1_w8(0xFFB900u + i * 0x80u, 7u);
        sor1_w8(0xFFB950u + i * 0x80u, (uint8_t)(i == 0u ? 1u : i == 1u ? 0u : 2u));
    }
    sor1_tiles_unpack(0x00352003u);
    sor1_kosinski(0x071C6Cu, 0xFF8000u);
    sor1_tilemaps(4u);
    sor1_byte_maps(0x14131211u);
    sor1_byte_maps(0x00001615u);
}

/* @routine $0018D4
 * A player's mark on the select screen, at the character +$58 (0 to 2 from the left). Left
 * and right move it, past the other player's: the character it leaves gets the palette at
 * $0019F0 and +$5C clear, the one it comes to that at $0019F6 and +$5C set. A button takes the
 * character ($FFFF1E, $FFFF1F). */
void sor1_select_mark(uint32_t mark) {
    sor1_w16(mark + 0x54u, sor1_r16(mark + 0x54u) | sor1_r16(first(mark) ? 0xFFFC04u : 0xFFFC08u));
    if (sor1_r8(mark + 0x30u) == 0u) {
        sor1_w16(mark + 0x18u, 0x000Au);
        sor1_state_next(mark, 0x071EFCu, first(mark) ? 0u : 2u, 0u);
        return;
    }
    const uint8_t pressed = sor1_r8(mark + 0x55u);
    const uint16_t at = sor1_r16(mark + 0x58u);
    if (sor1_r8(mark + 0x5Au) != 0u || pressed == 0u) return;
    if ((pressed & 0xF0u) != 0u) {
        sor1_w8(mark + 0x5Au, 1u);
        sor1_w16(0xFFF908u, (uint16_t)(sor1_r16(0xFFF908u) + 1u));
        sor1_w8(first(mark) ? 0xFFFF1Eu : 0xFFFF1Fu, sor1_data(0x001A0Eu + at, 1u)[0]);
        sor1_sound_queue(0xBAu);
        return;
    }
    const uint32_t step = (pressed & 8u) != 0u ? 0x0019E4u : 0x0019EAu;
    uint16_t to = sor1_be16(sor1_data(step + at * 2u, 2u));
    if (sor1_r8(0xFFFF18u) != 1u && sor1_r16((first(mark) ? 0xFFB880u : 0xFFB800u) + 0x58u) == to)
        to = sor1_be16(sor1_data(step + to * 2u, 2u));
    sor1_w16(mark + 0x58u, to);
    sor1_w8(0xFFB95Cu + at * 0x80u, 0u);
    sor1_w8(0xFFB95Cu + to * 0x80u, 1u);
    (void)sor1_palette_load(0x0019F0u + at * 2u);
    sor1_w16(mark + 0x10u, sor1_be16(sor1_data(0x0019FCu + to * 2u, 2u)));
    (void)sor1_palette_load(0x0019F6u + to * 2u);
    sor1_sound_queue(0xB9u);
}

/* The next step of a character's states, with an animation of its own. */
static void next(uint32_t object, uint8_t state, uint16_t offset) {
    sor1_w8(object + 0x30u, state);
    sor1_animation_own(object, offset);
}

/* @routine $001A12
 * A character of the select screen (+$50), by its state (+$30, two numbers each): it
 * stands (2, 4), or, chosen, does its moves in turn (6 to $E, $10). */
void sor1_select_character(uint32_t object) {
    sor1_select_change(object);
    const uint8_t who = sor1_r8(object + 0x50u), state = sor1_r8(object + 0x30u);
    const bool one = who == 1u;
    switch (state >> 1) {
    case 0: {
        const uint8_t *place = sor1_data(0x001A96u + who * 8u, 8u);
        sor1_w16(object + 0x10u, sor1_be16(place));
        sor1_w16(object + 0x14u, sor1_be16(place + 2));
        sor1_w16(object + 0x18u, sor1_be16(place + 4));
        sor1_w8(object + 0x30u, (uint8_t)(state + 1u));
        sor1_w8(object + 0x51u, 1u);
        sor1_state_next(object, sor1_be32(sor1_data(0x001A8Au + who * 4u, 4u)), one ? 0u : 2u, sor1_be16(place + 6));
        sor1_frame_time(object);
        return;
    }
    case 1: {
        const uint8_t left = (uint8_t)(sor1_r8(object + 0x0Du) - 1u);
        sor1_w8(object + 0x0Du, left);
        if (left == 0u) next(object, (uint8_t)(state + 2u), one ? 4u : 6u);
        return;
    }
    case 2:
        sor1_frame_step(object);
        if (sor1_r8(object + 0x0Au) == (one ? 11u : 2u)) next(object, (uint8_t)(state - 2u), one ? 0u : 2u);
        return;
    case 3: case 4: case 5:
        sor1_frame_step(object);
        if (sor1_r8(object + 0x0Au) != (one && state >= 0x0Au ? 6u : 3u)) return;
        sor1_sound_queue(0xA6u);
        next(object, (uint8_t)(state + 2u), (uint16_t)(sor1_r16(object + 8u) + (state + 2u >= 0x0Au ? 4u : 0u)));
        return;
    case 6: {
        sor1_frame_step(object);
        const uint8_t frame = sor1_r8(object + 0x0Au);
        if (who == 2u && frame >= 3u) {
            if (sor1_r32(object + 0x24u) == 0u) sor1_w32(object + 0x24u, 0xFFF90000u);
            sor1_move(object);
            if (sor1_r16(object + 0x18u) < 0x00C0u) {
                sor1_gravity_slow_fall(object);
                return;
            }
            sor1_w32(object + 0x24u, 0u);
            sor1_w16(object + 0x18u, 0x00C0u);
            next(object, 0x10u, 0x0Eu);
            sor1_sound_queue(0xA1u);
            return;
        }
        if (frame != 4u) return;
        sor1_w16(object + 0x5Eu, 0x0012u);
        next(object, (uint8_t)(state + 2u), one ? 0u : 2u);
        return;
    }
    case 7: {
        const uint16_t left = (uint16_t)(sor1_r16(object + 0x5Eu) - 1u);
        sor1_w16(object + 0x5Eu, left);
        if (left == 0u) sor1_w8(object + 0x30u, 2u);
        return;
    }
    case 8: {
        const uint8_t left = (uint8_t)(sor1_r8(object + 0x0Du) - 1u);
        sor1_w8(object + 0x0Du, left);
        if (left != 0u) return;
        sor1_w16(object + 0x5Eu, 0x0012u);
        next(object, 0x0Eu, 2u);
        return;
    }
    default: sor1_outside_slice(0x001A20u); return;
    }
}
