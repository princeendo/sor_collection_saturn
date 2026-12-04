/*
 * $001B0C sor2_draw_tall_digit: the digit in D0 (low four bits), the VDP
 * write command in D1. Its callers ($001CA6, $001CC4) read none of the
 * registers it leaves; work RAM and the port writes are compared.
 *
 * @every 5
 * @mutant s/sor2_vdp_ctrl(0x8F80u);/sor2_vdp_ctrl(0x8F02u);/
 * @mutant s/(digit \& 0x0Fu) << 1/(digit \& 0x07u) << 1/
 * @mutant s/sor2_vdp_data((uint16_t)(tile + 1u));/sor2_vdp_data((uint16_t)(tile + 2u));/
 * @mutant s/TILE_TALL0 = 0x5Cu/TILE_TALL0 = 0x5Du/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_tall_digit((uint16_t)in->d[0], in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x001B0Cu, call, "sor2_draw_tall_digit", 2u)
