/*
 * $022A56 sor2_ending_screen_on: no inputs; its callers read no register
 * it leaves. Work RAM and the port writes, in order, are compared.
 *
 * @from 131180
 * @every 1
 * @mutant s/0x40000003u, 0xE1A8u/0x40000003u, 0xE1A9u/
 * @mutant s/0xE1A8u, 0x06FFu/0xE1A8u, 0x06FEu/
 * @mutant s/start_text(0x022AA8u)/start_text(0x022AEEu)/
 * @mutant s/sor2_w8(TEXT_9150, 0xFFu);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_ending_screen_on();
    return true;
}

SOR2_PARITY_ENTRY(0x022A56u, call, "sor2_ending_screen_on", 0u)
