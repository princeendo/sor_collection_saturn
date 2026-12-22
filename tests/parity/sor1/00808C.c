/*
 * $00808C sor1_cells_fill: the command D0, the last column D1 and row D2, the cell D4. No result.
 *
 * @sweep FFFF00 0 0  --setreg D1 2 --setreg D2 1 --setreg D4 8123
 * @mutant s/row <= last_row/row < last_row/
 * @mutant s/i <= last_column/i < last_column/
 * @mutant s/+= 0x00800000u/+= 0x01000000u/
 * @mutant s/VDP_DATA, cell/VDP_DATA, 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_cells_fill(in->d[0], in->d[1] & 0xFFFFu, in->d[2] & 0xFFFFu, (uint16_t)in->d[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x00808Cu, call, "sor1_cells_fill", 0u)
