/*
 * $003354 sor2_bg_scroll_wave_columns: Stage 3, section 8, through
 * $003162's jump. D3.B (the wave's last column word) is compared with
 * D6.W, D7.W and A6 (unchanged), and work RAM (the line table from
 * $FFE7B0 and the column table at $FFEBB0, staged for VSRAM). The sweeps
 * move the phase $FFFC72 (its high byte, both turns), its low byte's
 * bits 0 and 1, and the camera X off and onto $FE40.
 *
 * @from 33500
 * @every 3
 * @sweep FFFC72 -1024 1024 --step 256 --max 32
 * @sweep FFFC22 0 0 --or8 FFFC73 01 --max 64
 * @sweep FFFC22 0 0 --or8 FFFC73 02 --max 64
 * @sweep FFFC22 0 0 --set8 FFFC72 FF --or8 FFFC73 02 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC72 01 --or8 FFFC73 03 --max 32
 * @sweep FFFC22 0 0 --set8 FFFC22 FE --set8 FFFC23 40 --max 64
 * @sweep FFFC22 1 1 --max 64
 * @mutant s/!= WAVE_COLUMNS_X) {/!= 0xFE41u) {/
 * @mutant s/0u - (step << 7)/0u - (step << 6)/
 * @mutant s/(int32_t)step >> 2/(int32_t)step >> 1/
 * @mutant s/if ((sor2_r8(PHASE + 1u) \& 0x02u) != 0u) step = 0u - step;//
 * @mutant s/i < 10u/i < 9u/
 * @mutant s/else d2 = (uint16_t)(0u - d2);//
 * @mutant s/(uint32_t)sor2_r16(PHASE) \* 2u/(uint32_t)sor2_r16(PHASE) * 4u/
 * @mutant s/in.d3 = (uint8_t)d3;//
 * @mutant s/sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) | 0x01u));//
 * @mutant s/(sor2_r8(PHASE + 1u) ^ 0x02u)/(sor2_r8(PHASE + 1u) ^ 0x03u)/
 * @mutant s/sor2_w16(PHASE, (uint16_t)(phase - 0x200u));/sor2_w16(PHASE, (uint16_t)(phase - 0x100u));/
 * @mutant s/sor2_w16(at, 0u);/sor2_w16(at, 1u);/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | d2;/    (void)d2;/
 * @mutant s/        in.d2 \&= 0xFFFF0000u;/        (void)0;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_wave_columns(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003354u, call, "sor2_bg_scroll_wave_columns", 0u)
