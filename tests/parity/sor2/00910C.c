/*
 * $00910C sor2_area_setup: the caller's D3.B. Its callers read no
 * register it leaves. Every call is captured (63; 7 in Stage 1).
 * Replays stop at the first frame wait, right after $FFFCC9 is cleared.
 *
 * Not checked here: everything past that wait. With @through-waits the
 * later stages' captures reach area handlers outside the slice ($009B6E
 * and others) and the capture spec has no way to keep them out; on Stage
 * 1's seven captures alone, through-waits replays (outside this spec)
 * give 3 passes and 4 that the reference cannot finish in 1,000,000
 * instructions (the walk-in after the tail $00A482).
 *
 * @every 1
 * @sweep FFFC22 0 0 --set8 FFFCC9 FF
 * @mutant s/sor2_w8(0xFFFFFCC9u, 0u);/sor2_w8(0xFFFFFCC9u, 1u);/
 * @mutant s/    sor2_w8(0xFFFFFCC9u, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_area_setup((uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00910Cu, call, "sor2_area_setup", 2u)
