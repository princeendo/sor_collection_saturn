/*
 * $024016 sor2_story_text_row: the row in D2.W; its callers read D2's
 * word, compared.
 *
 * @every 1
 * @sweep FF9016 0 40
 * @mutant s/(int16_t)row >= (int16_t)TEXT_ROWS/(int16_t)row > (int16_t)TEXT_ROWS/
 * @mutant s/TEXT_ROWS = 0x20u/TEXT_ROWS = 0x1Fu/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_story_text_row((uint16_t)in->d[2]) == (uint16_t)ref->end.d[2];
}

SOR2_PARITY_ENTRY(0x024016u, call, "sor2_story_text_row", 0u)
