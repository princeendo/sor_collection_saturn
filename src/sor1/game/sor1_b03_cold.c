/* Batch 3, entries off the hot path: the main menu and lines of text. */
#include "sor1_game.h"

SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $001564
 * The main menu's cursor, object $FFB800: up and down move the choice (+$40, 0-2,
 * the last one at +$42); without a second pad ($FFFA09) choice 1 is passed over.
 * Then its sprite at $FFDA00. */
void sor1_menu_cursor(void) {
    const uint32_t object = 0xFFB800u;
    if (sor1_r16(object + 0x30u) == 0u) {
        sor1_w16(object + 0xCu, 0x1010u);
        sor1_w16(object + 0x30u, 2u);
    }
    const uint8_t pressed = sor1_r8(0xFFFC05u) & 3u;
    uint16_t choice = sor1_r16(object + 0x40u);
    if (pressed != 0u) {
        sor1_sound_queue(0xB9u);
        sor1_w16(object + 0x42u, choice);
        if ((pressed & 1u) != 0u) {
            choice = choice == 0u ? 2u : (uint16_t)(choice - 1u);
        } else {
            choice = choice >= 2u ? 0u : (uint16_t)(choice + 1u);
        }
        sor1_w16(object + 0x40u, choice);
    }
    uint8_t left = (uint8_t)(sor1_r8(object + 0xDu) - 1u), frame = sor1_r8(object + 0xAu);
    if (left == 0u) {
        left = sor1_r8(object + 0xCu);
        frame = frame + 1u >= 2u ? 0u : (uint8_t)(frame + 1u);
        sor1_w8(object + 0xAu, frame);
    }
    sor1_w8(object + 0xDu, left);
    if (sor1_r8(0xFFFA09u) == 1u && choice == 1u) {
        choice = sor1_data(0x001630u + sor1_r16(object + 0x42u), 1u)[0];
        sor1_w16(object + 0x40u, choice);
    }
    sor1_w16(0xFFDA00u, sor1_be16(sor1_data(0x00162Au + choice * 2u, 2u)));
    sor1_w32(0xFFDA02u, sor1_be32(sor1_data(0x001622u + frame * 4u, 4u)));
    sor1_w16(0xFFDA06u, 0x00F0u);
    sor1_w32(0xFFDA08u, 0u);
}

/* @routine $0017DA
 * Blink: $FFF903's low bit changes after 300 frames, then after 8, and $FFF906
 * takes the frame for it. */
void sor1_select_blink(void) {
    const uint16_t left = (uint16_t)(sor1_r16(0xFFF900u) - 1u);
    sor1_w16(0xFFF900u, left);
    if (left != 0u) return;
    const uint8_t phase = sor1_r8(0xFFF903u);
    sor1_w8(0xFFF903u, phase ^ 1u);
    sor1_w16(0xFFF900u, (phase & 1u) != 0u ? 300u : 8u);
    sor1_w8(0xFFF906u, sor1_data(0x001800u + sor1_r16(0xFFF902u), 1u)[0]);
}

/* @routine $01290A
 * `last` + 1 one-byte cells of text, `add` added to each, from the VDP command
 * `command`. Returns the address after them (A6). */
uint32_t sor1_text_send(uint32_t text, uint32_t command, uint16_t add, uint32_t last) {
    const uint8_t *cells = sor1_data(text, last + 1u);
    sor1_dev_write(VDP_CTRL, command, 4u);
    for (uint32_t i = 0; i <= last; i++) sor1_dev_write(VDP_DATA, (uint16_t)(cells[i] + add), 2u);
    return text + last + 1u;
}
