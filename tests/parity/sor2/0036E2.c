/*
 * $0036E2 sor2_bg_scroll_row_layers: Stage 7, sections 0-4, through
 * $003162's jump. D3.B is compared, and work RAM (the line table from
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
 * @mutant s/return (uint8_t)near;/return (uint8_t)x;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_bg_scroll_row_layers() == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x0036E2u, call, "sor2_bg_scroll_row_layers", 0u)
