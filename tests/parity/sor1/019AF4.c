/*
 * $019AF4 sor1_plane_draw: the plane A1, the block map A2, the queue A3. No result.
 *
 * @sweep FFFF00 0 0 --set8 2 04 --set8 3 80
 * @mutant s/0x42u) == 2u/0x42u) == 9u/
 * @mutant s/row < 16u/row < 15u/
 * @mutant s/x, 0x500u, 0x600u/x, 0x400u, 0x600u/
 * @mutant s/x, 0x500u, 0x600u/x, 0x500u, 0x500u/
 * @mutant s/sor1_r16(plane + 2u) - 0x60u/sor1_r16(plane + 2u) - 0x50u/
 * @mutant s/0x0Au) - 0x60u);/0x0Au) - 0x50u);/
 * @mutant s/0x2Eu) << 4/0x2Eu) << 3/
 * @mutant s/i <= last;/i < last;/
 * @mutant s/i \* 0x12u/i * 0u/
 * @mutant s/row <= last_row/row < last_row/
 * @mutant s/x, width, 0x100u/x, width, 0x80u/
 * @mutant s/plane + 0x0Eu, y);/plane + 0x0Eu, 0u);/
 * @mutant s/+ 0x10u));/+ 0x20u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_plane_draw(in->a[1], in->a[2], in->a[3]);
    return true;
}

SOR1_PARITY_ENTRY(0x019AF4u, call, "sor1_plane_draw", 1u)
