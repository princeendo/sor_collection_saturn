/*
 * $0081A4 sor1_nemesis: the stream A0 to work RAM at A4. No result. The code table is left out (D-141).
 *
 * @dead $FFF600 $FFF7FF
 * @mutant s/0xFFFFu\], out, size)/0xFFFFu], out, size - 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_nemesis(in->a[0], in->a[4]);
    return true;
}

SOR1_PARITY_ENTRY(0x0081A4u, call, "sor1_nemesis", 0u)
