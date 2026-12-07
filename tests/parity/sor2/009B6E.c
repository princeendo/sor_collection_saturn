/*
 * $009B6E sor2_area_setup_009b6e ($0098DC's handler, through $00910C's
 * jump at $009382): the stage script's timer $FFFA40 = $E0. No
 * registers; $00910C's callers read none it leaves. Work RAM is
 * compared (6 calls on the route from frame 16966).
 *
 * @through-waits
 * @every 1
 * @from 16961
 * @mutant s/sor2_w16(SCRIPT_TIMER, 0x00E0u);/sor2_w16(SCRIPT_TIMER, 0x00E1u);/
 * @mutant s/sor2_w16(SCRIPT_TIMER, 0x00E0u);/sor2_w8(SCRIPT_TIMER, 0xE0u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_area_setup_009b6e();
    return true;
}

SOR2_PARITY_ENTRY(0x009B6Eu, call, "sor2_area_setup_009b6e", 0u)
