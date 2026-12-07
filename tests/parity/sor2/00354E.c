/*
 * $00354E sor2_bg_scroll_sway_y: Stage 5, sections 0-4, through $003162's
 * jump; no register its callers read changes. Work RAM is compared.
 *
 * @from 63820
 * @every 13
 * @mutant s/sor2_w16(BACK_Y, sor2_stage_sway());/sor2_w16(BACK_Y, (uint16_t)(sor2_stage_sway() + 1u));/
 * @mutant s/^    sor2_w16(BACK_X, sor2_r16(CAMERA_X));/    sor2_w16(BACK_X, sor2_r16(CAMERA_Y));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_sway_y();
    return true;
}

SOR2_PARITY_ENTRY(0x00354Eu, call, "sor2_bg_scroll_sway_y", 0u)
