/*
 * $003332 sor2_bg_scroll_half_x: Stage 3, sections 0 and $0A, through
 * $003162's jump; no register its callers read changes. Work RAM is
 * compared. The sweep makes the camera X negative.
 *
 * @from 26340
 * @every 9
 * @sweep FFFC22 0 0 --or8 FFFC22 80
 * @mutant s/sor2_w16(BACK_X, asr16(sor2_r16(CAMERA_X), 1u));/sor2_w16(BACK_X, asr16(sor2_r16(CAMERA_X), 2u));/
 * @mutant s/sor2_w16(BACK_X, asr16(sor2_r16(CAMERA_X), 1u));/sor2_w16(BACK_X, (uint16_t)(sor2_r16(CAMERA_X) >> 1));/
 * @mutant s/static void back_y_camera(void) { sor2_w16(BACK_Y, sor2_r16(CAMERA_Y)); }/static void back_y_camera(void) { sor2_w16(BACK_Y, sor2_r16(CAMERA_X)); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_half_x();
    return true;
}

SOR2_PARITY_ENTRY(0x003332u, call, "sor2_bg_scroll_half_x", 0u)
