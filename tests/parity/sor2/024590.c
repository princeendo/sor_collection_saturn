/*
 * $024590 sor2_ending_load_font: no inputs; its caller reads no register
 * it leaves. Work RAM and the port writes and the Z80 bus reads, in
 * order, are compared.
 *
 * @from 131170
 * @every 1
 * @device-reads
 * @mutant s/sor2_vram_fill(0x41000000u, 0x007Fu);/sor2_vram_fill(0x41000000u, 0x007Eu);/
 * @mutant s/sor2_vdp_ctrl32(0x94069380u);/sor2_vdp_ctrl32(0x94069381u);/
 * @mutant s/sor2_vdp_ctrl(0x0080u);/sor2_vdp_ctrl(0x0000u);/
 * @mutant s/sor2_vdp_ctrl32(0x41800000u);/sor2_vdp_ctrl32(0x41820000u);/
 * @mutant s/sor2_w16(FONT_9032, 0x8000u);//
 * @mutant s/FONT_STREAM = 0x02FF80u/FONT_STREAM = 0x02FF81u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_load_font();
    return true;
}

SOR2_PARITY_ENTRY(0x024590u, call, "sor2_ending_load_font", 0u)
