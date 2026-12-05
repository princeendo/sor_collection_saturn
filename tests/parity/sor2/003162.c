/*
 * $003162 sor2_scroll_background: no register input. Its callers read
 * none of the registers it leaves; work RAM and the port writes (from
 * $003BE0 and $003CCA) are compared. The route calls it about once a
 * frame; @every 24 keeps the 512 captures in Stage 1 (stage 0), whose
 * sections run the handlers $003218, $00322C, $00323A and $003252. The
 * sweeps move the last column and row drawn off the background's, and
 * the row below and above it.
 *
 * @every 24
 * @sweep FFFC80 -2 0 --max 640
 * @sweep FFFC82 -2 2 --max 640
 * @mutant s/(uint16_t)(sor2_r16(CAMERA_X) \* 2u)/(uint16_t)(sor2_r16(CAMERA_X) * 3u)/
 * @mutant s/(int16_t)x >> 2/(int16_t)x >> 1/
 * @mutant s/y < last ? 0u : ROW_BELOW/y > last ? 0u : ROW_BELOW/
 * @mutant s/if (x != sor2_r16(LAST_COLUMN))/if (1)/
 * @mutant s/if (y == last) return;//
 * @mutant s/sor2_w16(DRAW_Y, sor2_r16(BACK_Y));/sor2_w16(DRAW_Y, sor2_r16(BACK_X));/
 * @mutant s/sor2_w16(DRAW_X, sor2_r16(BACK_X));/sor2_w16(DRAW_X, sor2_r16(BACK_Y));/
 * @mutant s/sor2_w16(BACK_X, sor2_r16(CAMERA_X));/sor2_w16(BACK_X, sor2_r16(CAMERA_X)); draw_tail();/
 * @mutant s/case 0x003252u:/case 0x003254u:/
 * @mutant s/TAIL_LISTS = 0x003DF6u/TAIL_LISTS = 0x003DE4u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_scroll_background();
    return true;
}

SOR2_PARITY_ENTRY(0x003162u, call, "sor2_scroll_background", 0u)
