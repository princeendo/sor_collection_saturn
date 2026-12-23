/* Batch 33, cold: the options screen's difficulty and the pads' buttons. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* Rows of cells from bytes, `add` set in each, from the VDP command `command`. */
static void cells(const uint8_t *from, uint32_t command, uint32_t columns, uint32_t rows, uint16_t add) {
    for (uint32_t y = 0; y < rows; y++, command += 0x800000u) {
        sor1_dev_write(VDP_CTRL, command, 4u);
        for (uint32_t x = 0; x < columns; x++) sor1_dev_write(VDP_DATA, *from++ | add, 2u);
    }
}

/* @routine $0012E4
 * The options screen's difficulty ($FFFFC6): 7 cells of the table at $0012FE. `add` (D4)
 * is the palette of a chosen or another line. */
void sor1_options_level(uint16_t add) {
    cells(sor1_data(0x0012FEu + (uint32_t)((int16_t)sor1_r16(0xFFFFC6u) * 7), 7u), 0x44A40003u, 7u, 1u, add);
}

/* @routine $001370
 * The same for the buttons ($FFFFC8): 5 rows of 16 cells of the table at $01C9FC. */
void sor1_options_buttons(uint16_t add) {
    cells(sor1_data(0x01C9FCu + (uint32_t)((int16_t)sor1_r16(0xFFFFC8u) * 80), 80u), 0x45A40003u, 16u, 5u, add);
}
