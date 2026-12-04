/*
 * $0011E4 sor2_vblank_idle: a bare RTS; its callers read no register. The
 * mutants give it work to show the replays would see any.
 *
 * @every 8
 * @mutant s/void sor2_vblank_idle(void) {}/void sor2_vblank_idle(void) { sor2_w8(0xFFFFFC4Bu, 0u); }/
 * @mutant s/void sor2_vblank_idle(void) {}/void sor2_vblank_idle(void) { sor2_vdp_ctrl(0x8F02u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_vblank_idle();
    return true;
}

SOR2_PARITY_ENTRY(0x0011E4u, call, "sor2_vblank_idle", 2u)
