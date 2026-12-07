/*
 * $003596 sor2_bg_scroll_sway_lines: Stage 5, sections 6-$0A, through
 * $003162's jump. D3.B is compared, and work RAM (the line table below
 * $FFEBB0, the longs below $FFA000, the sway step).
 *
 * @from 70800
 * @every 13
 * @mutant s/i < 176u/i < 175u/
 * @mutant s/i < 64u/i < 63u/
 * @mutant s/(uint16_t)(step - 0x300u)/(uint16_t)(step - 0x200u)/
 * @mutant s/uint32_t step = 0x00010000u;/uint32_t step = 0x00020000u;/
 * @mutant s/(void)sor2_stage_sway();//
 * @mutant s/layer = 0xFFFFA000u/layer = 0xFFFFA004u/
 * @mutant s/return (uint8_t)step;/return 1u;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_bg_scroll_sway_lines() == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x003596u, call, "sor2_bg_scroll_sway_lines", 0u)
