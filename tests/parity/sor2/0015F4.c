/*
 * $0015F4 sor2_vdp_init_regs: no register inputs; work RAM and the port
 * writes and version read, in order, are compared. The synthetic version
 * byte has bit 6 set on some captures and clear on others.
 *
 * @every 1
 * @device-reads
 * @sweep FFFDF4 0 0 --set8 FFFDFA 55 --set8 FFFDFB 55 --set8 FFFDFC 55 --set8 FFFDFD 55
 * @mutant s/\& 0x40u) != 0u)/\& 0x80u) != 0u)/
 * @mutant s/i < 15u; i++) sor2_vdp_ctrl/i < 14u; i++) sor2_vdp_ctrl/
 * @mutant s/i < 10u; i++) sor2_w8/i < 8u; i++) sor2_w8/
 * @mutant s/        sor2_w16(MODE2_COPY, mode2);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vdp_init_regs();
    return true;
}

SOR2_PARITY_ENTRY(0x0015F4u, call, "sor2_vdp_init_regs", 0u)
