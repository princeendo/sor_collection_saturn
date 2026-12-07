/*
 * $003448 sor2_bg_scroll_line_wave_low: Stage 3, sections $0C-$10,
 * through $003162's jump. D3.B is compared, and work RAM (the line table
 * below $FFEBB0). The sweep makes the phase's high byte negative (a
 * signed table index).
 *
 * @from 38000
 * @every 10
 * @sweep FFFC72 0 0 --or8 FFFC72 80 --max 32
 * @mutant s/i < 144u/i < 143u/
 * @mutant s/i < 14u \* 8u/i < 13u * 8u/
 * @mutant s/WAVE_LOW = 0x002098u/WAVE_LOW = 0x00209Au/
 * @mutant s/(uint8_t)(phase + 2u)/(uint8_t)(phase + 4u)/
 * @mutant s/sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 2u));//
 * @mutant s/return (uint8_t)h;/return (uint8_t)x;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_bg_scroll_line_wave_low() == (uint8_t)ref->end.d[3];
}

SOR2_PARITY_ENTRY(0x003448u, call, "sor2_bg_scroll_line_wave_low", 0u)
