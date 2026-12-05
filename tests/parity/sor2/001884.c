/*
 * $001884 sor2_fade_out: as $001824 (the colours at A6, the offset D6.W,
 * the count D7.W, the delay D1.W); a replay ends at its first frame wait,
 * so only the state kept before it is compared.
 *
 * @through-waits
 * @every 1
 * @mutant s/fade_begin(0u,/fade_begin(1u,/
 * @mutant s/sor2_w16(FADE_DELAY, delay)/sor2_w16(FADE_DELAY, (uint16_t)(delay + 1u))/
 * @mutant s/sor2_w16(FADE_OFFSET, offset)/sor2_w16(FADE_OFFSET, (uint16_t)(offset + 2u))/
 * @mutant s/sor2_w16(FADE_COUNT, count)/sor2_w16(FADE_COUNT, (uint16_t)(count + 1u))/
 * @mutant s/sor2_w32(FADE_SRC, src)/sor2_w32(FADE_SRC, src + 2u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_fade_out(in->a[6], (uint16_t)in->d[6], (uint16_t)in->d[7], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x001884u, call, "sor2_fade_out", 0u)
