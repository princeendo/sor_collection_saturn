/*
 * $0078AE sor1_block_four: the blocks A6, the block D0, the cells A4, the row offset D1; the cells after.
 *
 * @sweep FFFF00 0 0 --set8 FF4258 12 --set8 FF425C 34 --setreg A6 00FF4000 --setreg D0 4B
 * @mutant s/0x80008000u);$/0u);/
 * @mutant s/i < 4u; i++) {/i < 3u; i++) {/
 * @mutant s/cells + 4) |/cells) |/
 * @mutant s/to + (uint32_t)(int16_t)row/to - 4u + (uint32_t)(int16_t)row/
 * @mutant s/block << 3/block << 2/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_block_four(in->a[6], (uint16_t)in->d[0], in->a[4], (uint16_t)in->d[1]) & 0xFFFFFFu) == (ref->end.a[4] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x0078AEu, call, "sor1_block_four", 0u)
