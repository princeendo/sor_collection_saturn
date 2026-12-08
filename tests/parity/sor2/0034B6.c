/*
 * $0034B6 sor2_bg_scroll_layers_draw: Stage 4, sections 4-8, through
 * $003162's jump. D3.B, D6.W, D7.W and A6 (H + Q, or what the tail's
 * drawing leaves) are compared, and work RAM and the port writes. The
 * sweeps move the last column drawn off the background's, and make the
 * camera X negative.
 *
 * @from 47990
 * @every 11
 * @sweep FFFC80 -1 -1
 * @sweep FFFC22 0 0 --or8 FFFC22 80 --max 32
 * @mutant s/i < 17u/i < 16u/
 * @mutant s/i < 13u;/i < 12u;/
 * @mutant s/in.d3 = (uint8_t)hq;//
 * @mutant s/sor2_w16(at + 2u, q);/sor2_w16(at + 2u, h);/
 * @mutant s/const uint16_t hq = (uint16_t)(h + q);/const uint16_t hq = (uint16_t)(h + h);/
 * @mutant s/return sor2_scroll_draw_tail(in);/return in;/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | h;/    in.d2 = (in.d2 \& 0xFFFF0000u) | (uint16_t)(h + 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_layers_draw(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x0034B6u, call, "sor2_bg_scroll_layers_draw", 0u)
