/*
 * $0101FA sor2_duel_walls: no inputs; its caller reads no register it leaves. Off stage $0C
 * it does nothing; work RAM is compared.
 *
 * @route duel
 * @every 1
 * @from 2000
 * @mutant s/if (sor2_r16(STAGE) != WALL_STAGE) return;//
 * @mutant s/WALL_STAGE = 0x0Cu/WALL_STAGE = 0x00u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_duel_walls();
    return true;
}

SOR2_PARITY_ENTRY(0x0101FAu, call, "sor2_duel_walls", 0u)
