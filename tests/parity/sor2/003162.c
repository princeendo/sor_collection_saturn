/*
 * $003162 sor2_scroll_background: D3.B, D6.W, D7.W and A6 pass through,
 * or hold what the draws ($003BE0, $003CCA) and $0032D6 leave; the stage
 * frame $00762C passes them on to $008188. They are compared with work
 * RAM and the port writes. The route calls it about once a
 * frame; @every 24 keeps the 512 captures in Stage 1 (stage 0), whose
 * sections run the handlers $003218, $00322C, $00323A and $003252. The
 * sweeps move the last column and row drawn off the background's, and
 * the row below and above it; and take stage 2's handlers, which
 * $008790's captures run too: $003276 (area 0), $003288 (area 8; the
 * phase $FFFC72 0 to 14, and 0 with $FFFC11 $00 and $40) and $0032D6
 * (area $0A).
 *
 * @every 24
 * @sweep FFFC80 -2 0 --max 640
 * @sweep FFFC82 -2 2 --max 640
 * @sweep FFFC22 0 0 --set8 FFFC43 02 --set8 FFFC45 00
 * @sweep FFFC72 0 14 --set8 FFFC43 02 --set8 FFFC45 08
 * @sweep FFFC72 0 0 --set8 FFFC43 02 --set8 FFFC45 08 --set8 FFFC11 00
 * @sweep FFFC72 0 0 --set8 FFFC43 02 --set8 FFFC45 08 --set8 FFFC11 40
 * @sweep FFFC72 0 0 --set8 FFFC43 02 --set8 FFFC45 0A --set8 FFFC73 FE
 * @mutant s/(uint16_t)((int16_t)sor2_r16(CAMERA_X) >> 2)/(uint16_t)((int16_t)sor2_r16(CAMERA_X) >> 1)/
 * @mutant s/sor2_w16(PHASE, 0x40u)/sor2_w16(PHASE, 0x41u)/
 * @mutant s/\& 0x7Fu) == 0u/\& 0x3Fu) == 0u/
 * @mutant s/sor2_r16(PHASE) \& 0x0Eu/sor2_r16(PHASE) \& 0x06u/
 * @mutant s/i < 80u/i < 79u/
 * @mutant s/i < 22u \* 8u/i < 21u * 8u/
 * @mutant s/(uint8_t)(phase + 2u)/(uint8_t)(phase + 4u)/
 * @mutant s/(uint8_t)(sor2_r8(PHASE + 1u) + 2u)/(uint8_t)(sor2_r8(PHASE + 1u) + 1u)/
 * @mutant s/(uint16_t)(sor2_r16(CAMERA_X) \* 2u)/(uint16_t)(sor2_r16(CAMERA_X) * 3u)/
 * @mutant s/(int16_t)x >> 2/(int16_t)x >> 1/
 * @mutant s/y < last ? 0u : ROW_BELOW/y > last ? 0u : ROW_BELOW/
 * @mutant s/if (x != sor2_r16(LAST_COLUMN))/if (1)/
 * @mutant s/if (y == last) return in;//
 * @mutant s/sor2_w16(DRAW_Y, sor2_r16(BACK_Y));/sor2_w16(DRAW_Y, sor2_r16(BACK_X));/
 * @mutant s/sor2_w16(DRAW_X, sor2_r16(BACK_X));/sor2_w16(DRAW_X, sor2_r16(BACK_Y));/
 * @mutant s/sor2_w16(BACK_X, sor2_r16(CAMERA_X));/sor2_w16(BACK_X, sor2_r16(CAMERA_X)); (void)sor2_scroll_draw_tail(in);/
 * @mutant s/case 0x003252u:/case 0x003254u:/
 * @mutant s/TAIL_LISTS = 0x003DF6u/TAIL_LISTS = 0x003DE4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_left_t r = sor2_scroll_background(sor2_left_in(in));
    return sor2_left_matches(r, ref, SOR2_LEFT_ALL);
}

SOR2_PARITY_ENTRY(0x003162u, call, "sor2_scroll_background", 0u)
