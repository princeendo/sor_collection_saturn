/*
 * $0036E2 sor2_bg_scroll_row_layers: Stage 7, sections 0-4, through
 * $003162's jump. D3.B, D2 (D2.W = H) and the registers passed through
 * are compared, and work RAM (the line table from
 * $FFE7B0, the counter $FFFC72).
 *
 * @from 92900
 * @every 13
 * @mutant s/i < 8u;/i < 7u;/
 * @mutant s/i < 2u;/i < 1u;/
 * @mutant s/i < 4u;/i < 3u;/
 * @mutant s/i < 16u;/i < 15u;/
 * @mutant s/asr16(sor2_r16(PHASE), 1u)/asr16(sor2_r16(PHASE), 2u)/
 * @mutant s/sor2_w16(PHASE, (uint16_t)(sor2_r16(PHASE) + 1u));//
 * @mutant s/in.d3 = (uint8_t)near;/in.d3 = (uint8_t)x;/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | h;/    in.d2 = (in.d2 \& 0xFFFF0000u) | (uint16_t)(h + 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_left_matches(sor2_bg_scroll_row_layers(sor2_left_in(in)), ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x0036E2u, call, "sor2_bg_scroll_row_layers", 0u)
