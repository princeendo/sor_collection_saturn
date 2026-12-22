/*
 * $00810C sor1_pads_read: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF2A 00
 * @mutant s/0xA10005u/0xA10003u/
 * @mutant s/0xFFFC08u/0xFFFC06u/
 * @mutant s/0xFFFF30u/0xFFFF2Cu/
 * @mutant s/0xFFFF2Cu);/0xFFFF30u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_pads_read();
    return true;
}

SOR1_PARITY_ENTRY(0x00810Cu, call, "sor1_pads_read", 0u)
