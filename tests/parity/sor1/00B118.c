/*
 * $00B118 sor1_frame_cells: the object A0, the frame A1; callers go on from A1.
 *
 * @sweep FFB800 0 0 --set8 FFB800 07
 * @sweep FFB800 0 0 --set8 FFB800 01
 * @mutant s/type != 7u/type != 6u/
 * @mutant s/cells\[1\]/cells[0]/
 * @mutant s/frame + 2u/frame + 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_frame_cells(in->a[0], in->a[1]) == ref->end.a[1];
}

SOR1_PARITY_ENTRY(0x00B118u, call, "sor1_frame_cells", 0u)
