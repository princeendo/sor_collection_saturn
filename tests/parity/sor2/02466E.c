/*
 * $02466E sor2_ending_big_text_row: the letters at A0, the port in A1.
 * Its callers read no register it leaves. Work RAM and the port writes,
 * in order, are compared.
 *
 * @from 131650
 * @every 1
 * @mutant s/(uint16_t)(tile + 1u), 2u)/(uint16_t)(tile + 2u), 2u)/
 * @mutant s/+ sor2_r16(FONT_9032));/);/
 * @mutant s/if (c == 0u) return;/if (c == 0u \&\& text > 0x024000u) return;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_ending_big_text_row(in->a[0], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x02466Eu, call, "sor2_ending_big_text_row", 0u)
