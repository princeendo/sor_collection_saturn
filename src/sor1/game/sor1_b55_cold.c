/* Batch 55, the entry no route runs while a stage loads or plays. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_CTRL = 0xC00004 };

static bool mark_take(uint32_t address, uint8_t bit) {
    const uint8_t before = sor1_r8(address);
    sor1_w8(address, before & (uint8_t)~bit);
    return (before & bit) != 0u;
}

/* @routine $01260E
 * The screen of the best scores (state 3 of $FFE000): its tiles, maps, palette and music,
 * then the ten lines from $FFFF4A, 12 bytes each: marks, a score, a round, a name and a
 * number of the text at $012714. A line in one of the marks' colours (bits 7 and 6) loses the
 * mark, and every line the first $1B in its name. */
void sor1_scores_screen(void) {
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF48u), 2u);
    sor1_vdp_clear();
    sor1_w16(0xFFFF06u, 0u);
    sor1_w16(0xFFE000u, 3u);
    (void)sor1_palette_load(0x012922u);
    sor1_tiles_unpack(2u);
    sor1_byte_maps(0x00030201u);
    sor1_w16(0xFFFB06u, 0x0258u);
    sor1_scores_sort();
    sor1_sound_queue(0x8Du);
    sor1_dev_write(VDP_CTRL, sor1_r16(0xFFFF46u), 2u);
    uint32_t command = 0x43940003u;
    for (uint32_t line = 0xFFFF4Au; line < 0xFFFFC2u; line += 12u, command += 0x01000000u) {
        const uint8_t marks = sor1_r8(line);
        uint16_t colour = (marks & 0x80u) != 0u ? 0x2000u : (marks & 0x40u) != 0u ? 0x4000u : 0u;
        (void)sor1_number_send(line + 1u, command, 2u, colour + 0x1Bu);
        (void)sor1_number_send(line + 5u, command + 0x00120000u, 0u, colour + 0x1Bu);
        colour = mark_take(line, 0x80u) ? 0x2000u : mark_take(line, 0x40u) ? 0x4000u : 0u;
        for (uint32_t i = 7u; i < 10u; i++) {
            if (sor1_r8(line + i) != 0x1Bu) continue;
            sor1_w8(line + i, 0u);
            break;
        }
        (void)sor1_text_send(line + 7u, command + 0x001E0000u, colour, 2u);
        const uint16_t stage = (uint16_t)(sor1_r16(line + 10u) * 7u);
        (void)sor1_text_send(0x012714u + (uint32_t)(int32_t)(int16_t)stage, command + 0x002C0000u, colour, 6u);
    }
}
