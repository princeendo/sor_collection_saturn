/*
 * $017FC2 sor1_dma_next: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA5A 01 --set8 FFFB54 00 --set8 FFFB55 00
 * @sweep FFFF00 0 0 --set8 FFFA5A 01 --set8 FFFB54 01 --set8 FFFB55 5E
 * @sweep FFFF00 0 0 --set8 FFFA5A 01 --set8 FFFB54 01 --set8 FFFB55 68
 * @sweep FFFF00 0 0 --set8 FFFA5A 01 --set8 FFFB54 01 --set8 FFFB55 9A
 * @sweep FFFF00 0 0 --set8 FFFA5A 01 --set8 FFFB54 01 --set8 FFFB55 A4
 * @mutant s/at < 0x168u/at <= 0x168u/
 * @mutant s/at >= 0x1A4u/at > 0x1A4u/
 * @mutant s/record + 6)/record + 2)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_dma_next();
    return true;
}

SOR1_PARITY_ENTRY(0x017FC2u, call, "sor1_dma_next", 0u)
