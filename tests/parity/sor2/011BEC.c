/*
 * $011BEC $sor2_item_pieces: the object in A2. Its caller $010AF0 reads no register it
 * leaves; work RAM is compared.
 *
 * @every 1
 * @mutant s/i < 7u/i < 6u/
 * @mutant s/^        sor2_free_slot_chain(self);//
 * @mutant s/PIECE_SPEEDS = 0xFFFFA900u/PIECE_SPEEDS = 0xFFFFA908u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_item_pieces(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x011BECu, call, "sor2_item_pieces", 2u)
