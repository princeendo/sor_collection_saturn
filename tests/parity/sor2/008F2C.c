/*
 * $008F2C sor2_draw_bcd6_at: the BCD bytes in A0, the VDP command in D1.
 * Its callers write on through A1 = $C00000 and read nothing else; work
 * RAM and the port writes are compared.
 *
 * @every 1
 * @mutant s/VDP_DATA + 4u, cmd, 4u/VDP_DATA + 4u, cmd + 0x10000u, 4u/
 * @mutant s/sor2_draw_bcd6(bcd, VDP_DATA)/sor2_draw_bcd6(bcd + 1u, VDP_DATA)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_bcd6_at(in->a[0], in->d[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x008F2Cu, call, "sor2_draw_bcd6_at", 0u)
