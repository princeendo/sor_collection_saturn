/*
 * $001CA6 sor2_draw_timer: no input. Its callers read none of the
 * registers it leaves; work RAM and the port writes are compared.
 *
 * @every 3
 * @sweep FFFC3C 0 65280 --step 256 --set8 FFFC3C 00 --max 4
 * @mutant s/0x51260003u/0x51240003u/
 * @mutant s/(uint16_t)(t >> 4)/(uint16_t)t/
 * @mutant s/0x51280003u/0x51260003u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_draw_timer();
    return true;
}

SOR2_PARITY_ENTRY(0x001CA6u, call, "sor2_draw_timer", 2u)
