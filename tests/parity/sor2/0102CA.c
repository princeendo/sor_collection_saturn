/*
 * $0102CA sor2_duel_win_letters: no inputs; its callers read no register it leaves. Replays run
 * through the frame waits to the return (@through-waits): work RAM, the
 * port writes and the number of waits are compared. The at-least-1.0
 * step (an eighth of the way that rounds to 0) needs a distance under 8
 * raw units, which the two captures (the table's start places) never
 * reach: it has no mutant. +$1E's low bits are rewritten by the object pass in each
 * frame wait, so its mutant clears bit 4 instead.
 *
 * @route duel
 * @every 1
 * @from 2800
 * @through-waits
 * @mutant s/0x43200002u/0x43000002u/
 * @mutant s/0x8000u) | 0x0419u/0x8000u) | 0x0418u/
 * @mutant s/sor2_w16(STEPS, 0x1Eu);/sor2_w16(STEPS, 0x1Du);/
 * @mutant s/(int32_t)d >> 3/(int32_t)d >> 2/
 * @mutant s/LETTER_COUNT = 13u/LETTER_COUNT = 12u/
 * @mutant s/obj + 0x0Cu, 0x009Eu/obj + 0x0Cu, 0x009Cu/
 * @mutant s/x += 0x00100000u/x += 0x00080000u/
 * @mutant s/0x00500000u - /0x00480000u - /
 * @mutant s/x = (uint16_t)(x + 0x10u)/x = (uint16_t)(x + 0x11u)/
 * @mutant s/obj + 0x1Eu, 0x10u/obj + 0x1Eu, 0x00u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    (void)sor2_duel_win_letters();
    return true;
}

SOR2_PARITY_ENTRY(0x0102CAu, call, "sor2_duel_win_letters", 0u)
