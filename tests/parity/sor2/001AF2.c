/*
 * $001AF2 sor2_draw_text_at: the record at A0. Its callers read only A1
 * ($C00000, unchanged) after it. Work RAM and the port writes are
 * compared.
 *
 * @every 1
 * @mutant s/sor2_draw_text(rec + 4u, VDP_DATA)/sor2_draw_text(rec + 5u, VDP_DATA)/
 * @mutant s/sor2_vdp_ctrl32(sor2_be32(sor2_data(rec, 4u)))/sor2_vdp_ctrl32(sor2_be32(sor2_data(rec, 4u)) + 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_text_at(in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x001AF2u, call, "sor2_draw_text_at", 0u)
