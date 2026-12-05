/*
 * $0016F6 sor2_vram_fill: the VRAM write command in D5 and the fill
 * length in D7.W (its callers' $1F, $7F, $DFF and $FFF). Its callers read
 * no register it leaves. Work RAM and the port writes and VDP status
 * reads, in order, are compared.
 *
 * @every 1
 * @device-reads
 * @mutant s/sor2_vdp_ctrl((uint16_t)(sor2_r16(MODE2_COPY) | MODE2_DMA));/sor2_vdp_ctrl(sor2_r16(MODE2_COPY));/
 * @mutant s/(uint32_t)(len >> 8) << 16/(uint32_t)(len >> 7) << 16/
 * @mutant s/(uint32_t)(len \& 0xFFu))/(uint32_t)(len \& 0x7Fu))/
 * @mutant s/sor2_vdp_ctrl(0x9780u)/sor2_vdp_ctrl(0x9781u)/
 * @mutant s/cmd | 0x40000080u/cmd | 0x40000000u/
 * @mutant s/sor2_dev_write(VDP_DATA, 0u, 1u)/sor2_dev_write(VDP_DATA, 0u, 2u)/
 * @mutant s/VDP_DMA_BUSY = 0x0002u/VDP_DMA_BUSY = 0x0004u/
 * @mutant s/sor2_vdp_ctrl(0x8F02u)/sor2_vdp_ctrl(0x8F00u)/
 * @mutant s/sor2_vdp_ctrl(0x8F01u)/sor2_vdp_ctrl(0x8F02u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vram_fill(in->d[5], (uint16_t)in->d[7]);
    return true;
}

SOR2_PARITY_ENTRY(0x0016F6u, call, "sor2_vram_fill", 0u)
