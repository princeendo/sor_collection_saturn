/*
 * $0034A4 sor2_bg_scroll_eighth_x: Stage 4, sections 0 and 2, through
 * $003162's jump; no register its callers read changes. Work RAM is
 * compared. The sweep makes the camera X negative.
 *
 * @from 44300
 * @every 7
 * @sweep FFFC22 0 0 --or8 FFFC22 80
 * @mutant s/asr16(sor2_r16(CAMERA_X), 3u)/asr16(sor2_r16(CAMERA_X), 2u)/
 * @mutant s/asr16(sor2_r16(CAMERA_X), 3u)/(uint16_t)(sor2_r16(CAMERA_X) >> 3)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_eighth_x();
    return true;
}

SOR2_PARITY_ENTRY(0x0034A4u, call, "sor2_bg_scroll_eighth_x", 0u)
