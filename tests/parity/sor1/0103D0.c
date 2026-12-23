/*
 * $0103D0 sor1_fill128: the address A1, the value D1; the end A1.
 *
 * @sweep FFFF00 0 0  --setreg A1 FFFFD800 --setreg D1 12345678
 * @mutant s/dst + 64u, value/dst + 60u, value/
 * @mutant s/return dst + 128u/return dst + 124u/
 * @mutant s/sor1_fill64(dst, value)/sor1_fill64(dst, 0u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_fill128(in->a[1], in->d[1]) & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x0103D0u, call, "sor1_fill128", 0u)
