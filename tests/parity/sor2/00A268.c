/*
 * $00A268 sor2_vdp_display_on: no inputs; its callers read no register
 * it leaves. Work RAM and the control port write are compared.
 *
 * @route duel
 * @every 1
 * @from 1900
 * @sweep FFFC22 0 0 --set8 FFFDF7 04 --max 16
 * @mutant s/| 0x40u/| 0x20u/
 * @mutant s/sor2_vdp_ctrl(sor2_r16(VDP_REG1));/sor2_vdp_ctrl((uint16_t)(sor2_r16(VDP_REG1) ^ 1u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vdp_display_on();
    return true;
}

SOR2_PARITY_ENTRY(0x00A268u, call, "sor2_vdp_display_on", 0u)
