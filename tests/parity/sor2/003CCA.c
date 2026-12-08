/*
 * $003CCA sor2_draw_row: the map list in A0, the row's offset below the
 * camera in D4.W, the VDP command in D5. D3.B, D6.W, D7.W and A6 are
 * left for the stage frame $00762C's callers; they are compared with work
 * RAM and the port writes.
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
 * @mutant s/    in.d2 = ((uint32_t)(y \& 0xF8u) << 20) | 0xFFFFu;/    in.d2 = ((uint32_t)(y \& 0xF8u) << 20);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_draw_row(in->a[0], (uint16_t)in->d[4], in->d[5], sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003CCAu, call, "sor2_draw_row", 0u)
