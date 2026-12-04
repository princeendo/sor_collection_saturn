/*
 * $0016B8 sor2_clear_vscroll: no input, no result its caller reads (D5,
 * D6, D7 are overwritten there). The port writes are compared.
 *
 * @every 1
 * @mutant s/VSRAM_WORDS = 40u/VSRAM_WORDS = 39u/
 * @mutant s/VSRAM_START = 0x40000010u/VSRAM_START = 0x40000000u/
 * @mutant s/sor2_vdp_data(0u);/sor2_vdp_data(0x0100u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_vscroll();
    return true;
}

SOR2_PARITY_ENTRY(0x0016B8u, call, "sor2_clear_vscroll", 0u)
