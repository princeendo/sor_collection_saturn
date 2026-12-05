/*
 * $001C40 sor2_load_font: no inputs; its callers read no register it
 * leaves. Work RAM and the port writes and the Z80 bus reads, in order,
 * are compared. The sweep sets the tile base to another value first.
 *
 * @every 1
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC13 00
 * @mutant s/FONT_TILE_BASE = 0x8760u/FONT_TILE_BASE = 0x8761u/
 * @mutant s/sor2_dev_write(Z80_BUS, 0x0100u, 2u)/sor2_dev_write(Z80_BUS, 0x0100u, 1u)/
 * @mutant s/Z80_BUS, 1u) \& 0x01u)/Z80_BUS, 1u) \& 0x02u)/
 * @mutant s/0x940593F0u/0x940593F1u/
 * @mutant s/sor2_vdp_ctrl(0x0083u)/sor2_vdp_ctrl(0x0003u)/
 * @mutant s/sor2_vdp_ctrl32(0x70000003u)/sor2_vdp_ctrl32(0x70000083u)/
 * @mutant s/sor2_vdp_data(sor2_be16(sor2_data(FONT_FIRST_WORD, 2u)))/sor2_vdp_data(1u)/
 * @mutant s/sor2_dev_write(Z80_BUS, 0x0000u, 2u)/sor2_dev_write(Z80_BUS, 0x0000u, 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_load_font();
    return true;
}

SOR2_PARITY_ENTRY(0x001C40u, call, "sor2_load_font", 0u)
