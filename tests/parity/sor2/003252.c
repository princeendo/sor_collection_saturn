/*
 * $003252 sor2_layer_scroll_half: no register inputs; $003162's callers
 * read no register it leaves. Work RAM is compared. The sweeps set
 * $FFFC11's bit 3 and a negative stage X scroll.
 *
 * @every 3
 * @sweep FFFC22 0 0 --or8 FFFC11 08
 * @sweep FFFC22 0 0 --or8 FFFC22 80
 * @mutant s/\& 0x0Cu) >> 1/\& 0x04u) >> 1/
 * @mutant s/(uint16_t)((int16_t)sor2_r16(CAMERA_X) >> 1)/(uint16_t)(sor2_r16(CAMERA_X) >> 1)/
 * @mutant s/SCROLL_BASES = 0x00326Eu/SCROLL_BASES = 0x003270u/
 * @mutant s/(int16_t)sor2_r16(CAMERA_X) >> 1)/(int16_t)sor2_r16(CAMERA_X) >> 2)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_layer_scroll_half();
    return true;
}

SOR2_PARITY_ENTRY(0x003252u, call, "sor2_layer_scroll_half", 0u)
