/*
 * $0085A2 sor1_kosinski: the stream A0 to work RAM at A1. No caller reads A0 or A1
 * after it.
 *
 * @mutant s/memcpy(\&g_wram\[dst \& 0xFFFFu\], out, size)/memcpy(\&g_wram[dst \& 0xFFFFu], out, size - 1u)/
 * @mutant s/memcpy(\&g_wram\[dst \& 0xFFFFu\], out, size)/memcpy(\&g_wram[dst \& 0xFFFFu], out + 1, size - 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_kosinski(in->a[0], in->a[1]);
    return true;
}

SOR1_PARITY_ENTRY(0x0085A2u, call, "sor1_kosinski", 0u)
