/*
 * $00AEEE sor1_draw_list_sort: the list A6, its count D0. No result.
 *
 * @sweep FFB801 0 0 --or8 FFB801 80
 * @sweep FFB881 0 0 --or8 FFB881 80
 * @mutant s/if (its < depth) continue/if (its <= depth) continue/
 * @mutant s/its == depth \&\&/its != its \&\&/
 * @mutant s/at + 2u < end; at/at + 4u < end; at/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_draw_list_sort(in->a[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x00AEEEu, call, "sor1_draw_list_sort", 0u)
