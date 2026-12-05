/*
 * $011C24 sor2_item_move_piece: the object in A0, the speeds in A4. Its
 * caller $011BEC reads A0 and A4 (the next call takes them); those are
 * compared, and work RAM.
 *
 * @every 2
 * @mutant s/<< 5);/<< 4);/
 * @mutant s/+ 0x1000u);/+ 0x1100u);/
 * @mutant s/speeds + 8u}/speeds + 4u}/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_piece_t r = sor2_item_move_piece(in->a[0], in->a[4]);
    return r.obj == ref->end.a[0] && r.speeds == ref->end.a[4];
}

SOR2_PARITY_ENTRY(0x011C24u, call, "sor2_item_move_piece", 0u)
