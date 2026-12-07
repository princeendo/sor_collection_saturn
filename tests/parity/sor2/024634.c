/*
 * $024634 sor2_ending_big_text: the record in A0. Its caller reads no
 * register it leaves. Work RAM and the port writes, in order, are
 * compared.
 *
 * @from 131650
 * @every 1
 * @mutant s/sor2_r16(FONT_9032) + 2u)/sor2_r16(FONT_9032) + 4u)/
 * @mutant s/sor2_r16(FONT_9032) - 2u)/sor2_r16(FONT_9032) - 1u)/
 * @mutant s/sor2_data(rec + 4u, 4u)/sor2_data(rec, 4u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_ending_big_text(in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x024634u, call, "sor2_ending_big_text", 0u)
