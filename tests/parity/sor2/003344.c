/*
 * $003344 sor2_bg_scroll_camera_draw: Stage 3, sections 2-6, through
 * $003162's jump. D3.B, D6.W, D7.W and A6 hold what the tail's drawing
 * leaves (compared), and work RAM and the port writes. The sweep moves
 * the last column drawn off the background's, so the tail draws.
 *
 * @from 28300
 * @every 9
 * @sweep FFFC80 -1 -1
 * @mutant s/return sor2_scroll_draw_tail(in);/return in;/
 * @mutant s/^    sor2_w16(BACK_X, sor2_r16(CAMERA_X));/    sor2_w16(BACK_X, sor2_r16(CAMERA_Y));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_camera_draw(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003344u, call, "sor2_bg_scroll_camera_draw", 0u)
