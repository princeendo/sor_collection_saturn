/*
 * $008F36 sor2_draw_bcd6: the BCD bytes in A0, the port in A1. Its
 * callers read only A1, which it does not change; work RAM and the port
 * writes are compared.
 *
 * @every 1
 * @sweep 00 0 65535 --step 7 --set8 00 00 --set8 01 00 --set8 02 00 --max 2
 * @sweep 02 0 65280 --step 256 --set8 00 00 --set8 01 00 --set8 02 00 --max 4
 * @mutant s/|| i == 5u/|| i == 4u/
 * @mutant s/TILE_BLANK = 0x20u/TILE_BLANK = 0x21u/
 * @mutant s/TILE_DIGIT0 = 0x30u/TILE_DIGIT0 = 0x31u/
 * @mutant s/(uint8_t)(b >> 4)/(uint8_t)(b >> 3)/
 * @mutant s/sor2_dev_write(port,/sor2_dev_write(port + 2u,/
 * @mutant s/if (digit != 0u || i == 5u) leading = false;/if (digit != 0u) leading = false;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_bcd6(in->a[0], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x008F36u, call, "sor2_draw_bcd6", 0u)
