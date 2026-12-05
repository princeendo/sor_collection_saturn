/*
 * $003CCA sor2_draw_row: the map list in A0, the row's offset below the
 * camera in D4.W, the VDP command in D5. Its callers ($003856, $003912)
 * read none of the registers it leaves; work RAM and the port writes are
 * compared.
 *
 * @every 7
 * @mutant s/if (c <= 0x14u)/if (c <= 0x13u)/
 * @mutant s/c + 12u, 2u/c + 11u, 2u/
 * @mutant s/c - 20u, 2u/c - 21u, 2u/
 * @mutant s/(this_half + PLANE_HALF) \& PLANE_HALF/this_half/
 * @mutant s/block_cells(blocks\[2\])/block_cells(blocks[1])/
 * @mutant s/(sor2_r16(DRAW_Y) + below)/(sor2_r16(DRAW_Y) - below)/
 * @mutant s/0x20u - c, 2u/0x1Fu - c, 2u/
 * @mutant s/block_cells(blocks\[1\]) + sx16(cell_y)/block_cells(blocks[1])/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_row(in->a[0], (uint16_t)in->d[4], in->d[5]);
    return true;
}

SOR2_PARITY_ENTRY(0x003CCAu, call, "sor2_draw_row", 0u)
