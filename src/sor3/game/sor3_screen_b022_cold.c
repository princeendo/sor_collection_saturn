/* The table of the best scores. */
#include "sor3_b022.h"

SOR3_COLD_CODE

enum { NEXT_CELL = 0x20000, FONT_CELL = 0x86B5, DIGIT_CELL = 0x86C0, BLANK = 0x1B };

/* The new buttons that go left, right, back and on. */
typedef struct { uint8_t left, right, back, on; } buttons_t;
SOR3_VALUE(buttons_t, k_buttons, SOR3_ARG({0x04, 0x08, 0x01, 0x02}), SOR3_ARG({0x14, 0x28, 0x01, 0x02}),
           SOR3_ARG({0x04, 0x08, 0x01, 0x02}));

/* @routine $04C720
 * @routine JP $001756
 * What the player asks for on the name's screen. Without a button the original leaves its
 * caller too. */
unsigned sor3_name_buttons(uint16_t *column, uint16_t *button) {
    const uint8_t fresh = sor3_r8(0xFFF705);
    const buttons_t *const b = &SOR3_ED(k_buttons);
    if ((fresh & b->left) != 0u) {
        *column = (uint16_t)(*column - 2u);
        *button = 0u;
    } else if ((fresh & b->right) != 0u) {
        *column = (uint16_t)(*column + 2u);
        *button = 2u;
    } else if ((fresh & b->back) != 0u) {
        *button = 4u;
    } else if ((fresh & b->on) != 0u) {
        *button = 6u;
    } else {
        return 1u;
    }
    return 0u;
}

static uint32_t put(uint32_t command, uint32_t cell) {
    sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
    sor3_dev_write(SOR3_VDP_DATA, cell & 0xFFFFu, 2u);
    return command + NEXT_CELL;
}

/* @routine $04CB28
 * A letter of a name; after the end ($1C) only blanks. */
uint32_t sor3_name_letter(uint8_t letter, uint8_t *ended, uint32_t font, uint32_t command, uint16_t cell) {
    if (*ended == 0u && letter == 0x1Cu) *ended = 1u;
    if (*ended != 0u) letter = BLANK;
    return put(command, (uint32_t)*sor3_data(font + letter, 1u) + FONT_CELL + cell);
}

/* @routine $04CB52
 * A digit of a score: how often `unit` goes into `rest`. */
uint32_t sor3_score_digit(uint32_t *rest, uint32_t unit, uint32_t command, uint16_t cell) {
    uint32_t digit = DIGIT_CELL;
    for (; *rest >= unit; *rest -= unit) digit++;
    return put(command, digit + cell);
}

/* @routine $04CF00
 * Nothing. */
void sor3_screen_4cf00(void) {}
