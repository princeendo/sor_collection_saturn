/*
 * $0080B0 sor2_panel_blank: the player in A2. Its callers read no
 * register it leaves; the port writes are compared.
 *
 * @every 1
 * @mutant s/for (unsigned r = 0; r < 4u; r++)/for (unsigned r = 0; r < 3u; r++)/
 * @mutant s/i < 17u; i++/i < 16u; i++/
 * @mutant s/- 0x00060000u;/- 0x00040000u;/
 * @mutant s/cmd += 0x00800000u;/cmd += 0x00400000u;/
 * @mutant s/sor2_vdp_data(BLANK_TILE);/sor2_vdp_data(0x0781u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_panel_blank(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0080B0u, call, "sor2_panel_blank", 2u)
