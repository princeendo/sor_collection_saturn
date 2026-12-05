/*
 * $00839C sor2_area_end_none: an RTS.
 *
 * The one mutant shows that the replays compare work RAM.
 *
 * @every 1
 * @mutant s/void sor2_area_end_none(void) {}/void sor2_area_end_none(void) { sor2_w8(0xFFFFFC4Au, 0x5Au); }/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_area_end_none();
    return true;
}

SOR2_PARITY_ENTRY(0x00839Cu, call, "sor2_area_end_none", 0u)
