/* Batch 60, the entries no route runs while a stage loads or plays: the bad ending's other
 * two texts, the start of its credits, and the cleared planes. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };
enum { STEP = 0xFFF910, LETTER = 0xFFF912, LETTER_COLOUR = 0xFFF462, CELL_WRITE = 0xFFF914, CELL = 0xFFF918 };
enum { TEXT_FIRST = 0x00898E, TEXT_SECOND = 0x0089A8, TEXT_LAST = 0x008DE6 };

static void next_step(void) { sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) + 2u)); }

/* @routine $0088DE
 * sor1_letter_start() for the text at $00898E. */
void sor1_letter_start_first(void) { sor1_letter_start(TEXT_FIRST); }

/* @routine $0088E8
 * sor1_letter_fade() for that text. */
void sor1_letter_fade_first(void) { sor1_letter_fade(TEXT_FIRST); }

static void letter_white(void) {
    sor1_w16(LETTER_COLOUR, 0x0EEEu);
    sor1_w8(0xFFFA01u, 1u);
}

/* @routine $0089DE
 * White for the letters, and the start of the first text's next letter. */
void sor1_letter_white_first(void) {
    letter_white();
    sor1_letter_start_first();
}

/* @routine $0089F8
 * The same for the text at $0089A8. */
void sor1_letter_white_second(void) {
    letter_white();
    sor1_letter_start(TEXT_SECOND);
}

/* @routine $0089F2
 * Fade the first text's letter out: sor1_letter_fade_out() ($008A0C) for the text at $00898E
 * (the original joins it at $008A10). */
void sor1_letter_fade_out_first(void) {
    uint16_t colour = (uint16_t)(sor1_r16(LETTER_COLOUR) - 0x222u);
    if (colour == 0u) {
        const uint16_t letter = sor1_r16(LETTER);
        const uint8_t *command = sor1_data(TEXT_FIRST, 4u);
        sor1_w16(CELL_WRITE, (uint16_t)(sor1_be16(command) + letter * 2u));
        sor1_w16(CELL_WRITE + 2u, sor1_be16(command + 2));
        sor1_w16(CELL, 0x07C0u);
        sor1_w16(STEP, (uint16_t)(sor1_r16(STEP) - 2u));
        sor1_w16(LETTER, (uint16_t)(letter + 1u));
        colour = 0x0EEEu;
    }
    sor1_w16(LETTER_COLOUR, colour);
    sor1_w8(0xFFFA01u, 1u);
}

/* @routine $008A4C
 * Start the credits' text at $008AE8, with their palette, and roll them. */
void sor1_credits_start(void) {
    sor1_w32(0xFFF922u, 0x00008AE8u);
    next_step();
    sor1_palette_load(0x01F98Cu);
    sor1_credits_roll();
}

/* @routine $008D6A
 * 2 in $FFB930; next step. */
void sor1_ending_b930(void) {
    sor1_w8(0xFFB930u, 2u);
    next_step();
}

/* @routine $008DD4
 * sor1_letter_start() for the text at $008DE6. */
void sor1_letter_start_last(void) { sor1_letter_start(TEXT_LAST); }

/* @routine $008DDC
 * sor1_letter_fade() for that text. */
void sor1_letter_fade_last(void) { sor1_letter_fade(TEXT_LAST); }

/* @routine $008DF2
 * Next step, and the first look at Start (sor1_ending_start_wait()). */
void sor1_ending_start_wait_first(void) {
    next_step();
    sor1_ending_start_wait();
}

/* @routine $007F00
 * Clear VRAM $C000-$EFFF, the four bytes at $F000 and the long at $FFDA00. */
void sor1_vram_planes_clear(void) {
    sor1_vram_c000_clear();
    sor1_vram_e000_clear();
    sor1_vram_d000_clear();
    sor1_dev_write(VDP_CTRL, 0x70000003u, 4u);
    sor1_dev_write(VDP_DATA, 0u, 4u);
    sor1_w32(0xFFDA00u, 0u);
}
