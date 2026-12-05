/*
 * $0016EC sor2_clear_plane_b: no inputs; its callers read no register it
 * leaves. Work RAM and the port writes and VDP status reads are compared.
 *
 * @every 1
 * @device-reads
 * @mutant s/sor2_vram_fill(VRAM_PLANE_B, 0x0FFFu)/sor2_vram_fill(VRAM_PLANE_B, 0x07FFu)/
 * @mutant s/VRAM_PLANE_B = 0x60000003u/VRAM_PLANE_B = 0x60000002u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_clear_plane_b();
    return true;
}

SOR2_PARITY_ENTRY(0x0016ECu, call, "sor2_clear_plane_b", 0u)
