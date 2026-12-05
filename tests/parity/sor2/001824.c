/*
 * $001824 sor2_fade_in: the colours at A6, the offset D6.W, the count
 * D7.W and the delay D1.W; its callers read no register it leaves. A
 * replay ends at its first frame wait ($001A18's VBlank boundary), so
 * only the fade's state kept before it (and the object pass inside the
 * wait) is compared: the steps after a wait have no check here.
 *
 * @through-waits
 * @every 1
 * @mutant s/fade_begin(7u,/fade_begin(6u,/
 * @mutant s/sor2_w16(FADE_DELAY, delay)/sor2_w16(FADE_DELAY, (uint16_t)(delay + 1u))/
 * @mutant s/sor2_w16(FADE_OFFSET, offset)/sor2_w16(FADE_OFFSET, (uint16_t)(offset + 2u))/
 * @mutant s/sor2_w16(FADE_COUNT, count)/sor2_w16(FADE_COUNT, (uint16_t)(count + 1u))/
 * @mutant s/sor2_w32(FADE_SRC, src)/sor2_w32(FADE_SRC, src + 2u)/
 * @mutant s/sor2_w16(FADE_WAIT, sor2_r16(FADE_DELAY));/sor2_w16(FADE_WAIT, (uint16_t)(sor2_r16(FADE_DELAY) + 1u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_fade_in(in->a[6], (uint16_t)in->d[6], (uint16_t)in->d[7], (uint16_t)in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x001824u, call, "sor2_fade_in", 0u)
