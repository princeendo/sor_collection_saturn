/*
 * $0036D8 sor2_bg_scroll_zero: Stage 6, section $0A, through $003162's
 * jump; no register its callers read changes. Work RAM is compared.
 *
 * @from 89890
 * @every 4
 * @mutant s/sor2_w16(BACK_Y, 0u);/sor2_w16(BACK_Y, 1u);/
 * @mutant s/sor2_w16(BACK_X, 0u);/sor2_w16(BACK_X, 1u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_zero();
    return true;
}

SOR2_PARITY_ENTRY(0x0036D8u, call, "sor2_bg_scroll_zero", 0u)
