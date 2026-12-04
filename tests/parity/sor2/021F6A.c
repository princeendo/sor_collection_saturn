/*
 * $021F6A sor2_sort_draw_order: $021F6A: no input; its caller ($020C86
 * in $020BDC) sets D6 and A4 next.
 *
 * @every 27
 * @mutant s/draw_depth(order\[i\]) >= draw_depth/draw_depth(order[i]) > draw_depth/
 * @mutant s/if (!draw_in_use(order\[j\]))/if (0)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_sort_draw_order();
    return true;
}

SOR2_PARITY_ENTRY(0x021F6Au, call, "sor2_sort_draw_order", 5u)
