/* Batch 18, the entries no route runs while a stage loads or plays: the story's and the
 * ending's objects, the best scores' numbers and the bad ending's letters. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };
enum { STEP = 0xFFF910, LETTER = 0xFFF912, CELL_WRITE = 0xFFF914, CELL = 0xFFF918, FADED = 0xFFF91A, WAIT = 0xFFF91C };
enum { LETTER_COLOUR = 0xFFF462 };

static void add_word(uint32_t at, uint16_t add) { sor1_w16(at, (uint16_t)(sor1_r16(at) + add)); }

/* @routine $00BAFE
 * One cell to VRAM `place`. Callers may leave anything in the high word of `place` (D0);
 * its low bits go in the unused bits of the VDP command. */
void sor1_cell_send(uint32_t place, uint16_t cell) {
    sor1_dev_write(VDP_CTRL, (0x4000u | (place & 0x3FFFu)) << 16 | (place >> 14 & 0xFFFFu), 4u);
    sor1_dev_write(VDP_DATA, cell, 2u);
}

/* @routine $00C31E
 * Make an object of kind $82 in group 1, with `value` in +$59 and $6C in +$66. Callers
 * go on from its address (A1). As in the original, a full group is not looked at. */
uint32_t sor1_make_82(uint8_t value) {
    uint32_t object;
    (void)sor1_object_find(1u, 0u, &object);
    sor1_w8(object, 0x82u);
    sor1_w8(object + 0x59u, value);
    sor1_w16(object + 0x66u, 0x6Cu);
    return object;
}

/* @routine $00C336
 * The next (+$58) of the story maps named at $00C356, with the cell number to add at
 * $00C35E. */
void sor1_story_map_next(uint32_t object) {
    const uint32_t index = sor1_r8(object + 0x58u);
    sor1_w8(object + 0x58u, (uint8_t)(index + 1u));
    sor1_story_map(sor1_data(0x00C356u + index, 1u)[0], sor1_be16(sor1_data(0x00C35Eu + index * 2u, 2u)), 0x800000u);
}

/* @routine $00BE2E
 * Load the next (+$58) story palette from number $10 on. */
void sor1_story_palette_next(uint32_t object) {
    const uint8_t index = sor1_r8(object + 0x58u);
    sor1_w8(object + 0x58u, (uint8_t)(index + 1u));
    sor1_palette_load(sor1_story_palette((uint8_t)(index + 0x10u)));
}

/* @routine $009152
 * Back to game mode 0 when $FFFB06 is 0, or when a pad has bit 7 (Start) newly pressed
 * and $FFFC06 is 0. */
void sor1_restart_check(void) {
    if (sor1_r16(0xFFFB06u) != 0u) {
        if (sor1_r8(0xFFFC06u) != 0u || ((sor1_r8(0xFFFC05u) | sor1_r8(0xFFFC09u)) & 0x80u) == 0u) return;
    }
    sor1_w16(0xFFFF00u, 0u);
}

/* @routine $012888
 * `last` + 1 bytes of digits at `digits` to the VDP from `command` on, each cell added
 * to `first`. A first byte below $10 has no tens cell, and a first byte $FF is the one
 * cell 5 in `first`'s palette. Callers go on from the address after (A6). */
uint32_t sor1_number_send(uint32_t digits, uint32_t command, uint32_t last, uint16_t first) {
    const uint8_t value = sor1_r8(digits++);
    if (value != 0xFFu && value >= 0x10u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        sor1_dev_write(VDP_DATA, (uint16_t)(first + (value >> 4)), 2u);
    }
    sor1_dev_write(VDP_CTRL, command + 0x20000u, 4u);
    sor1_dev_write(VDP_DATA, value == 0xFFu ? (first & 0x6000u) + 5u : (uint16_t)(first + (value & 15u)), 2u);
    for (; last != 0u; last--) {
        const uint8_t pair = sor1_r8(digits++);
        sor1_dev_write(VDP_DATA, (uint16_t)(first + (pair >> 4)), 2u);
        sor1_dev_write(VDP_DATA, (uint16_t)(first + (pair & 15u)), 2u);
    }
    return digits;
}

/* @routine $00BA38
 * Add `delta` to plane A's line scroll ($FF5E00 up); `lines` as $00BA40's. */
void sor1_scroll_a_add(uint16_t delta, uint32_t lines) {
    uint32_t at = 0xFF5E00u + (lines & 0xFFFFu) * 4u;
    for (uint32_t left = (lines >> 16) + 1u; left != 0u; left--, at += 4u) add_word(at, delta);
}

/* @routine $00CFA4
 * Colour $446 at `colour`, and have the palette sent. */
void sor1_colour_446(uint32_t colour) {
    sor1_w16(colour, 0x0446u);
    sor1_w8(0xFFFA01u, 1u);
}

/* A text that appears letter by letter: its first cell's VDP command, then a cell
 * number a letter; 0 is a space, $FE and $FF end it. The VBlank handler's cell for
 * letter `letter`, `cell` being its number and palette. */
static void letter_cell(uint32_t text, uint16_t letter, uint16_t cell) {
    const uint8_t *command = sor1_data(text, 4u);
    sor1_w16(CELL_WRITE, (uint16_t)(sor1_be16(command) + letter * 2u));
    sor1_w16(CELL_WRITE + 2u, sor1_be16(command + 2));
    sor1_w16(CELL, cell);
}

/* @routine $0088F2
 * Start the next letter ($FFF912) of `text`, in the palette whose colour fades in, and
 * go to the next step; at the text's end go one step more. The original enters here
 * with the text at $0089A8, and at $0088F6 with another in A1. */
void sor1_letter_start(uint32_t text) {
    uint8_t letter;
    while ((letter = sor1_data(text + 4u + sor1_r16(LETTER), 1u)[0]) == 0u) add_word(LETTER, 1u);
    if (letter >= 0xFEu) {
        add_word(STEP, 4u);
        sor1_w16(LETTER, 0u);
        return;
    }
    letter_cell(text, sor1_r16(LETTER), (uint16_t)(0x67C0u + letter));
    sor1_w16(FADED, 0u);
    add_word(STEP, 2u);
}

/* @routine $008942
 * Fade that letter's colour in, a level a frame. After seven, put the letter in palette
 * 0, set the colour back to black and go back a step for the next letter. The original
 * enters here with the text at $0089A8, and at $008946 with another in A1. */
void sor1_letter_fade(uint32_t text) {
    uint16_t level = sor1_r16(FADED);
    if (level == 7u) {
        const uint16_t letter = sor1_r16(LETTER);
        letter_cell(text, letter, (uint16_t)(0x07C0u + sor1_data(text + 4u + letter, 1u)[0]));
        add_word(STEP, 0xFFFEu);
        add_word(LETTER, 1u);
        level = 0u;
    }
    sor1_w16(LETTER_COLOUR, (uint16_t)(level * 0x222u));
    add_word(FADED, 1u);
    sor1_w8(0xFFFA01u, 1u);
}

/* @routine $0089BC
 * Set a wait of $28 frames; next step. */
void sor1_letters_wait_start(void) {
    sor1_w16(WAIT, 0x28u);
    add_word(STEP, 2u);
}

/* @routine $0089C8
 * Count the wait down; the next step at 0. */
void sor1_letters_wait(void) {
    add_word(WAIT, 0xFFFFu);
    if (sor1_r16(WAIT) == 0u) add_word(STEP, 2u);
}

/* @routine $0089D4
 * Back to the first letter; next step. */
void sor1_letters_again(void) {
    add_word(STEP, 2u);
    sor1_w16(LETTER, 0u);
}

/* @routine $008A0C
 * Fade the letter's colour out, a level a frame. At black, clear the letter's cell, set
 * the colour back to white and go back a step for the next letter. */
void sor1_letter_fade_out(void) {
    uint16_t colour = (uint16_t)(sor1_r16(LETTER_COLOUR) - 0x222u);
    if (colour == 0u) {
        letter_cell(0x0089A8u, sor1_r16(LETTER), 0x07C0u);
        add_word(STEP, 0xFFFEu);
        add_word(LETTER, 1u);
        colour = 0x0EEEu;
    }
    sor1_w16(LETTER_COLOUR, colour);
    sor1_w8(0xFFFA01u, 1u);
}
