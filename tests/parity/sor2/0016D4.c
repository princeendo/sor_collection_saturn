/*
 * $0016D4 sor2_clear_window: no inputs; its caller reads no register it
 * leaves. Work RAM and the port writes and VDP status reads are compared.
 *
 * @every 1
 * @device-reads
 * @mutant s/0x0DFFu/0x0EFFu/
 * @mutant s/VRAM_WINDOW = 0x50000003u/VRAM_WINDOW = 0x50000002u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_window();
    return true;
}

SOR2_PARITY_ENTRY(0x0016D4u, call, "sor2_clear_window", 0u)
