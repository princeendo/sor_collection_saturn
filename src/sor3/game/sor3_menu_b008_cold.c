/* Japan's opening picture, and two states of a boss. */
#include "sor3_b008.h"

SOR3_COLD_CODE

/* Sets of six words for the VDP's registers: where the planes lie and how large they are. */
SOR3_ADDR_ALL(k_jp_planes, 0x014386);

/* @routine JP $014354
 * `set` is 0 or 12. */
void sor3_jp_planes_14354(uint16_t set) {
    const uint8_t *const words = sor3_data(k_jp_planes + (uint32_t)(int16_t)set, 12u);
    for (uint32_t i = 0u; i < 6u; i++) sor3_dev_write(SOR3_VDP_CTRL, sor3_be16(words + 2u * i), 2u);
}

/* The command of a plane's next row: these planes are 128 cells wide, not 64. */
enum { NEXT_ROW = 1 << 24 };

/* @routine JP $01439E
 * Rows of cells to a plane, as $000C52. */
void sor3_jp_rows_1439e(uint32_t src, uint32_t command, uint16_t rows, uint16_t columns) {
    const uint32_t n = columns + 1u;
    for (uint32_t row = 0u; row <= rows; row++, src += 2u * n, command += NEXT_ROW) {
        sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
        sor3_dev_cells(sor3_data(src, 2u * n), n);
    }
}

/* @routine JP $0143BE
 * The same with one cell throughout, as $000C72. */
void sor3_jp_fill_143be(uint16_t cell, uint32_t command, uint16_t rows, uint16_t columns) {
    for (uint32_t row = 0u; row <= rows; row++, command += NEXT_ROW) {
        sor3_dev_write(SOR3_VDP_CTRL, command, 4u);
        for (uint32_t i = 0u; i <= columns; i++) sor3_dev_write(SOR3_VDP_DATA, cell, 2u);
    }
}

/* The opening picture's state: how far it is open and the step of the table (two bytes each);
 * how far the left part is out of the picture; its cells, the columns less one, the command for
 * them; where the two parts are scrolled to, their distance and where each starts. */
enum { OPEN = 0xFFF682, OUT = 0xFFF684, STEP = 0xFFF686, COLUMNS = 0xFFF68A, COMMAND = 0xFFF68C };
enum { LEFT_X = 0xFFF694, RIGHT_X = 0xFFF698, AT_ENDS = 0xFFF69C, APART = 0xFFF69E };
enum { LEFT_START = 0xFFF6A2, RIGHT_START = 0xFFF6A4 };
enum { ROWS = 15, ROW = 0x3E }; /* of the picture in work RAM, and a row's bytes */

/* Copy `columns` (at least 1) cells of each of the picture's rows, close together. */
static void part(uint32_t from, uint32_t to, uint16_t less_one) {
    for (uint32_t row = 0u; row < ROWS; row++, from += ROW) {
        for (uint32_t i = 0u; i <= less_one; i++, to += 2u) sor3_w16(to, sor3_r16(from + 2u * i));
    }
}

/* How much wider each step opens the picture, and then how fast the parts go apart (1/65536). */
SOR3_ADDR_ALL(k_jp_open, 0x014338);
SOR3_ADDR_ALL(k_jp_apart, 0x014350);

/* @routine JP $014230
 * Open the picture from its middle: two parts, wider each time, that go apart. */
bool sor3_jp_open_14230(void) {
    const uint16_t step = sor3_r16(STEP);
    const uint16_t open = (uint16_t)(sor3_r16(OPEN)
        + sor3_be16(sor3_data(k_jp_open + (uint32_t)(int16_t)step, 2u)));
    sor3_w16(OPEN, open);
    if (open < 0x80u) {
        sor3_w16(STEP, (uint16_t)(step + 2u));
        /* the first step is 8 wide, so the game has one column at least; with none the original
         * would copy 65,536 and overwrite work RAM */
        const uint32_t columns = open >> 3;
        if (columns == 0u) sor3_stop(SOR3_STOP_FAULT, 0x014296u, 0u);
        const uint16_t less_one = (uint16_t)(columns - 1u);
        sor3_w16(COLUMNS, less_one);
        sor3_w32(COMMAND, 0x44A80003u - (2u * columns << 16));
        part(0xFF0000u, 0xFF4000u, less_one);
        part(0xFF003Cu - 2u * columns, 0xFF5000u, less_one);
    } else if (sor3_r8(AT_ENDS) != 0u) {
        return true;
    }
    const uint32_t apart = sor3_r32(APART) + sor3_be32(sor3_data(k_jp_apart, 4u));
    sor3_w32(APART, apart);
    const uint16_t left = (uint16_t)(sor3_r16(LEFT_START) + (apart >> 16));
    const uint16_t right = (uint16_t)(sor3_r16(RIGHT_START) - (apart >> 16));
    sor3_w16(LEFT_X, (left & 0x8000u) != 0u ? left : 0u); /* from left of its place */
    sor3_w16(RIGHT_X, (right & 0x8000u) != 0u ? 0u : right);
    if (sor3_r16(LEFT_X) == 0u && sor3_r16(RIGHT_X) == 0u) sor3_w8(AT_ENDS, 1u);
    return false;
}

/* @routine JP $014938
 * Slide the picture in from the left, two columns at a time. */
bool sor3_jp_slide_14938(void) {
    const uint16_t out = (uint16_t)(sor3_r16(OUT) - 4u);
    const uint16_t less_one = (uint16_t)(sor3_r16(COLUMNS) + 4u);
    if ((out & 0x8000u) != 0u) {
        sor3_w16(OUT, 0u);
        sor3_w16(COLUMNS, 0u);
        sor3_w32(COMMAND, 0u);
        sor3_w32(LEFT_X, 0u);
        return true;
    }
    sor3_w16(OUT, out);
    sor3_w16(COLUMNS, less_one);
    sor3_w32(COMMAND, sor3_r32(COMMAND) - 0x40000u);
    part(0xFF2000u + out, 0xFF4000u, less_one);
    sor3_w8(LEFT_X + 1, sor3_r8(LEFT_X + 1) ^ 2u);
    return false;
}

/* A fade: frames to wait, steps done, and how many lines of 16 colours. */
enum { WAIT = 0xFFF50B, DONE = 0xFFF50C, LINES = 0xFFF529, COLOURS_CHANGED = 0xFFF500 };

/* Whether a fade's next step is due. */
static bool due(uint8_t wait) {
    const uint8_t left = (uint8_t)(sor3_r8(WAIT) - 1u);
    sor3_w8(WAIT, (left & 0x80u) != 0u ? wait : left);
    return (left & 0x80u) != 0u;
}

static void step_done(void) {
    sor3_w8(COLOURS_CHANGED, 1u);
    sor3_w8(DONE, (uint8_t)(sor3_r8(DONE) + 1u));
}

/* How many colours the lines have, less one. The game sets 2 or 4 lines before a fade; with none
 * the original would change 65,536 colours and overwrite work RAM (`site`: the loop's end). */
static uint16_t colours_less_one(uint32_t site) {
    const uint32_t lines = sor3_r8(LINES);
    if (lines == 0u) sor3_stop(SOR3_STOP_FAULT, site, 0u);
    return (uint16_t)(16u * lines - 1u);
}

/* @routine JP $0144E0
 * Make colours darker, by 6 of 15 each time, three times. */
bool sor3_jp_darker_144e0(uint32_t colours, uint8_t wait) {
    if (sor3_r8(DONE) == 3u) return true;
    if (!due(wait)) return false;
    const uint16_t less_one = colours_less_one(0x014524u);
    for (uint32_t i = 0u; i <= less_one; i++) {
        const uint16_t colour = sor3_r16(colours + 2u * i);
        uint16_t darker = 0u;
        for (uint32_t shift = 0u; shift < 12u; shift += 4u) {
            const uint32_t part_of = colour >> shift & 15u;
            if (part_of > 6u) darker |= (uint16_t)((part_of - 6u) << shift);
        }
        sor3_w16(colours + 2u * i, darker);
    }
    step_done();
    return false;
}

/* A quarter more of the way between two colours for each step done, in even numbers. */
static uint16_t between(uint16_t from, uint16_t goal, uint32_t quarters) {
    uint16_t colour = 0u;
    for (uint32_t shift = 0u; shift < 12u; shift += 4u) {
        const uint32_t a = from >> shift & 15u, b = goal >> shift & 15u;
        const uint32_t way = (b < a ? a - b : b - a) * quarters >> 2 & 0xFFFEu;
        colour |= (uint16_t)((b < a ? a - way : a + way) << shift);
    }
    return colour;
}

static void fade(uint32_t goal, uint32_t colours, uint32_t from, uint16_t less_one) {
    const uint32_t quarters = sor3_r8(DONE) + 1u;
    for (uint32_t i = 0u; i <= less_one; i++) {
        const uint16_t to = sor3_be16(sor3_data(goal + 2u * i, 2u));
        sor3_w16(colours + 2u * i, between(sor3_r16(from + 2u * i), to, quarters));
    }
    step_done();
}

/* @routine JP $014542
 * Fade from the colours at `from` to those of the cartridge at `goal`, in four steps. */
bool sor3_jp_fade_14542(uint32_t goal, uint32_t colours, uint32_t from, uint8_t wait) {
    if (sor3_r8(DONE) == 4u) return true;
    if (due(wait)) fade(goal, colours, from, colours_less_one(0x0145B8u));
    return false;
}

/* @routine JP $0145D6
 * The same for one line but its first colour, from what it was before the first step. */
bool sor3_jp_fade_145d6(uint32_t goal, uint32_t colours, uint8_t wait) {
    enum { BEFORE = 0xFFF626 };
    if (sor3_r8(DONE) == 4u) return true;
    if (!due(wait)) return false;
    if (sor3_r8(DONE) == 0u) {
        for (uint32_t i = 0u; i < 60u; i += 4u) sor3_w32(BEFORE + i, sor3_r32(colours + 2u + i));
    }
    fade(goal + 2u, colours + 2u, BEFORE, 14u);
    return false;
}

/* @routine $0140D6
 * Nothing. */
void sor3_foe_140d6(uint32_t object) { (void)object; }

/* By how much a boss is off his place in each step of a picture, from 1 on. */
SOR3_ADDR(k_shakes, 0x014D50, 0x015BA2, 0x014D50);

/* @routine $014D14
 * Shake until the picture's steps are through, then the next state. */
void sor3_foe_shake_14d14(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    if ((flags & 1u) != 0u) {
        sor3_w16(object, 0x2Eu);
        sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | 0x64u);
        sor3_w8(object + 0x1Eu, flags & 0x7Fu);
        sor3_w16(object + 0x0Au, 0x2187u);
        return;
    }
    if (sor3_r16(object + 0x16u) != 1u) return;
    const uint32_t step = (uint32_t)(int16_t)(uint16_t)(2u * sor3_r16(object + 0x18u));
    sor3_w16(object + 0x38u, sor3_be16(sor3_data(SOR3_ED(k_shakes) + step, 2u)));
}
