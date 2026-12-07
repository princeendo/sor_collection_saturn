/*
 * $022AB8 sor2_ending_text_on: no inputs; its callers read no register
 * it leaves. Work RAM and the port writes, in order, are compared.
 *
 * @from 131530
 * @every 1
 * @mutant s/start_text(0x022AEEu)/start_text(0x022AA8u)/
 * @mutant s/sor2_w16(TEXT_9152, 8u);/sor2_w16(TEXT_9152, 9u);/
 * @mutant s/sor2_w8(TEXT_9150, 0xFFu);/sor2_w8(TEXT_9150, 0xFEu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_text_on();
    return true;
}

SOR2_PARITY_ENTRY(0x022AB8u, call, "sor2_ending_text_on", 0u)
