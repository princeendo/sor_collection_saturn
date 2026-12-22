/*
 * $01953A sor1_column_add: the queue A4, the place D2, the plane A1, the map A5, the last number A6; the end A4.
 *
 * @sweep FFFF00 0 0 --set8 FFE042 00 --set8 FFE043 02 --set8 FFE142 00 --set8 FFE143 02
 * @mutant s/== 2u ? 0x0Fu/== 2u ? 0x0Eu/
 * @mutant s/blocks \* 2u + 1u/blocks * 2u/
 * @mutant s/map += width/map += 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t end = sor1_column_add(in->a[4], (uint16_t)in->d[2], in->a[1], in->a[5], in->a[6]);
    return (end & 0xFFFFFFu) == (ref->end.a[4] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x01953Au, call, "sor1_column_add", 0u)
