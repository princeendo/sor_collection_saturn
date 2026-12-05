/*
 * $016958 sor2_signal_wait: Signal in A2, from its state table (the
 * pass reads nothing it leaves); work RAM is compared.
 * At X $40 exactly both ways agree on these captures (a player was
 * within $40), so that boundary has no mutant.
 *
 * @every 2
 * @sweep 20 -96 96 --max 32
 * @mutant s/t.dx > 0x40u/t.dx > 0x3Fu/
 * @mutant s/0xFFC80000u/0xFFC90000u/
 * @mutant s/0xFFFC0000u/0xFFFD0000u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_signal_wait(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016958u, call, "sor2_signal_wait", 2u)
