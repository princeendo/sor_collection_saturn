/*
 * $010CCC sor1_panel_number: the byte at A6. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFB02 59 --setreg A6 FFFFFB02
 * @sweep FFFF00 0 0 --set8 FFFB02 A7 --setreg A6 FFFFFB02
 * @mutant s/digits >> 4/digits >> 3/
 * @mutant s/digits \& 0x0Fu/digits \& 0x07u/
 * @mutant s/0xFF602Eu/0xFF602Cu/
 * @mutant s/0xFF6030u/0xFF6032u/
 * @mutant s/digits >> 4, 0x06C0u/digits >> 4, 0x06C1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_panel_number(in->a[6]);
    return true;
}

SOR1_PARITY_ENTRY(0x010CCCu, call, "sor1_panel_number", 0u)
