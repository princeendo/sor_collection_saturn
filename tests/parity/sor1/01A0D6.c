/*
 * $01A0D6 sor1_player_cells: the player A1, the commands D7 and D6. No result.
 *
 * @sweep FFB851 0 0 --set8 FFB851 01
 * @sweep FFB8D1 0 0 --set8 FFB8D1 01
 * @mutant s/0x51u, 0u);/0x51u, 1u);/
 * @mutant s/0x93209402u/0x93009402u/
 * @mutant s/0x01A160u + frame \* 6u/0x01A160u + frame * 4u/
 * @mutant s/0x01A53Eu + frame/0x01A538u + frame/
 * @mutant s/6u, body)/6u, part)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_cells(in->a[1], in->d[7], in->d[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x01A0D6u, call, "sor1_player_cells", 0u)
