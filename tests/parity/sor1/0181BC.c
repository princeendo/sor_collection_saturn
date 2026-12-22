/*
 * $0181BC sor1_dma_waiting: no arguments, no result.
 *
 * @sweep FFFA5A 0 0 --set8 FFFA5A 00
 * @sweep FFFA5A 0 0 --set8 FFFA5A 01
 * @mutant s/0xFFFA5Au) == 0u/0xFFFA5Au) != 0u/
 * @mutant s/0xFFFB6Au), 4u/0xFFFB64u), 4u/
 * @mutant s/0xFFFB68u), 2u/0xFFFB66u), 2u/
 * @mutant s/BUSREQ, 0x0000u/BUSREQ, 0x0100u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_dma_waiting();
    return true;
}

SOR1_PARITY_ENTRY(0x0181BCu, call, "sor1_dma_waiting", 0u)
