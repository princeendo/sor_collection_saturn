/*
 * $001844 sor1_select_cells: the object A1, the commands D7 and D6. No result.
 *
 * @sweep FFB951 0 0 --set8 FFB951 01 --set8 FFB952 01 --set8 FFB953 01
 * @mutant s/sor1_player_cells(object, body, part)/sor1_player_cells(object, part, body)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_select_cells(in->a[1], in->d[7], in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x001844u, call, "sor1_select_cells", 0u)
