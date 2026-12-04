/*
 * $001AFC sor2_draw_text: the string in A0, the port in A1. Its callers
 * read only A1, which it does not change; work RAM and the port writes
 * are compared. Captures include the loop's branch back to $001AFC
 * (the rest of a string).
 *
 * @every 3
 * @mutant s/if (c == 0u) return;/if (c == 0u || c == 0x20u) return;/
 * @mutant s/(uint16_t)(c + sor2_r16(FONT_BASE))/(uint16_t)(c + 1u + sor2_r16(FONT_BASE))/
 * @mutant s/sor2_dev_write(port,/sor2_dev_write(port + 4u,/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_draw_text(in->a[0], in->a[1]);
    return true;
}

SOR2_PARITY_ENTRY(0x001AFCu, call, "sor2_draw_text", 2u)
