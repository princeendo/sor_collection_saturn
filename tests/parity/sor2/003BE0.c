/*
 * $003BE0 sor2_draw_column: the map list in A0, the VDP command in D5.
 * D6.W (the command's low word) and A6 (the last cell address) are left
 * for the stage frame $00762C's callers; they are compared with work RAM
 * and the port writes; D3.B and D7.W pass through. The mask of the map bytes
 * (bits 0-5) is not checked: Stage 1's maps have bits 6 and 7 clear (an
 * unmasked mutant passes).
 *
 * @every 64
 * @mutant s/(0x150u - sor2_r16(DRAW_X))/(0x158u - sor2_r16(DRAW_X))/
 * @mutant s/0x20u - row, BLOCK_ROW/0x1Fu - row, BLOCK_ROW/
 * @mutant s/if (row != 0u)/if (row > 1u)/
 * @mutant s/sor2_vdp_ctrl(0x8F80u)/sor2_vdp_ctrl(0x8F40u)/
 * @mutant s/((x \& 0x1F8u) >> 2) << 16);/((x \& 0xF8u) >> 2) << 16);/
 * @mutant s/0xF8u) << 20)/0xF8u) << 19)/
 * @mutant s/block + sx16(width)/block + 1u/
 * @mutant s/(n \& 0x3Fu) \* 4u/(n \& 0x3Fu) * 2u/
 * @mutant s/sor2_vdp_ctrl(0x8F02u)/sor2_vdp_ctrl(0x8F00u)/
 * @mutant s/write_cells(lower + sx16(cell_x)/write_cells(lower + sx16(cell_y)/
 * @mutant s/    in.d2 = row == 0u ? 0u : ((uint32_t)(y \& 0xF8u) << 20) | 0xFFFFu;/    in.d2 = row == 0u ? 0u : ((uint32_t)(y \& 0xF8u) << 16) | 0xFFFFu;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_draw_column(in->a[0], in->d[5], sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003BE0u, call, "sor2_draw_column", 0u)
