/*
 * $00164C sor2_clear_screen: no inputs; its callers read no register it
 * leaves. Work RAM and the port writes and VDP status reads are compared.
 *
 * @every 1
 * @device-reads
 * @mutant s/CRAM_START = 0xC0000000u/CRAM_START = 0xC0000001u/
 * @mutant s/sor2_vdp_data(0u);/sor2_vdp_data(1u);/
 * @mutant s/^    sor2_clear_hscroll();$//
 * @mutant s/^    sor2_clear_vscroll();$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x00164Cu, call, "sor2_clear_screen", 0u)
