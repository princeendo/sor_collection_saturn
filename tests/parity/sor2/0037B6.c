/*
 * $0037B6 sor2_bg_scroll_hold: Stage 7, section $12, and Stage 8, section
 * 0, through $003162's jump: an RTS. Work RAM is compared; the mutants
 * show a write would be seen.
 *
 * @from 110140
 * @every 10
 * @mutant s/void sor2_bg_scroll_hold(void) {}/void sor2_bg_scroll_hold(void) { sor2_w16(BACK_X, 1u); }/
 * @mutant s/void sor2_bg_scroll_hold(void) {}/void sor2_bg_scroll_hold(void) { sor2_w16(PHASE, 1u); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_bg_scroll_hold();
    return true;
}

SOR2_PARITY_ENTRY(0x0037B6u, call, "sor2_bg_scroll_hold", 0u)
