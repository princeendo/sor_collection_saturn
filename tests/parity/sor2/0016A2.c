/*
 * $0016A2 sor2_clear_hscroll: no input, no result its caller reads. The
 * port writes are compared.
 *
 * @every 1
 * @mutant s/VRAM_HSCROLL = 0x58000003u/VRAM_HSCROLL = 0x54000003u/
 * @mutant s/vdp_data32(0u);/vdp_data32(1u);/
 * @mutant s/sor2_vdp_ctrl32(VRAM_HSCROLL);/sor2_vdp_ctrl32(VRAM_HSCROLL); vdp_data32(0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_hscroll();
    return true;
}

SOR2_PARITY_ENTRY(0x0016A2u, call, "sor2_clear_hscroll", 0u)
