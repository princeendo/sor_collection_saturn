/*
 * $00355E sor2_stage_sway: no object (A2 is the caller's). Its callers
 * read D0.W (the offset), which is compared.
 *
 * @from 63800
 * @every 1
 * @sweep FFFC72 0 120 --step 8 --max 16
 * @mutant s/(step \& 0x78u) >> 2/(step \& 0x78u) >> 3/
 * @mutant s/(step \& 0x78u)/(step \& 0x38u)/
 * @mutant s/(uint16_t)(step + 1u)/(uint16_t)(step + 2u)/
 * @mutant s/sor2_w16(SWAY_OFFSET, offset);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_stage_sway() == (uint16_t)ref->end.d[0];
}

SOR2_PARITY_ENTRY(0x00355Eu, call, "sor2_stage_sway", 2u)
