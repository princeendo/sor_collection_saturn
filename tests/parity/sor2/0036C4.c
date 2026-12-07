/*
 * $0036C4 sor2_bg_scroll_double_x_draw: Stage 6, sections 4-8, through
 * $003162's jump. D3.B, D6.W, D7.W and A6 hold what the tail's drawing
 * leaves (compared), and work RAM and the port writes. The sweep moves
 * the last column drawn off the background's.
 *
 * @from 82000
 * @every 15
 * @sweep FFFC80 -1 -1
 * @mutant s/(uint16_t)(sor2_r16(CAMERA_X) \* 2u)/(uint16_t)(sor2_r16(CAMERA_X) * 3u)/
 * @mutant s/return sor2_scroll_draw_tail(in);/return in;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_double_x_draw(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x0036C4u, call, "sor2_bg_scroll_double_x_draw", 0u)
