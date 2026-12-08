/*
 * $003616 sor2_bg_scroll_slide_lines_draw: Stage 6, sections 0 and 2,
 * through $003162's jump. Inputs: D3.B, D6.W, D7.W, A6 and D2
 * (sor2_left_in; D2.W is the one $003162's caller leaves, which the
 * handler writes 96 times). D3.B, D6.W, D7.W, A6 and D2 as the tail
 * leaves them are compared, with work RAM and the port writes. The sweeps
 * move the last column drawn off the background's, give another D2, and
 * set $FC74 off the camera X (the slide running).
 *
 * @from 78300
 * @every 7
 * @sweep FFFC80 -1 -1
 * @sweep FFFC22 0 0 --setreg D2 00005A3C
 * @sweep FFFC74 1 1
 * @mutant s/uint32_t d3 = 0x10000u, d6 = 0x200u;/uint32_t d3 = 0x10000u, d6 = 0x100u;/
 * @mutant s/if (x == sor2_r16(SPEED)) {/if (x != sor2_r16(SPEED)) {/
 * @mutant s/        sor2_w16(at, d2);/        sor2_w16(at, x);/
 * @mutant s/sor2_w32(a1, sor2_r32(a1) - d3);/sor2_w32(a1, sor2_r32(a1) + d3);/
 * @mutant s/(uint8_t)(p + 2u));/(uint8_t)(p + 4u));/
 * @mutant s/const uint16_t h = asr16(x, 1u);/const uint16_t h = asr16(x, 2u);/
 * @mutant s/    in.d6 = (uint16_t)d6;/    (void)d6;/
 * @mutant s/sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 2u));/sor2_w8(PHASE + 1u, (uint8_t)(sor2_r8(PHASE + 1u) + 1u));/
 * @mutant s/    in.d2 = (in.d2 \& 0xFFFF0000u) | h;/    in.d2 = (in.d2 \& 0xFFFF0000u) | x;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_bg_scroll_slide_lines_draw(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003616u, call, "sor2_bg_scroll_slide_lines_draw", 0u)
