/*
 * $007334 sor2_select_mark: the record in A0. Its callers reload every
 * register they read; work RAM is compared.
 *
 * @from 1405
 * @every 1
 * @sweep 0C -8 8 --step 1
 * @sweep 0C -8 8 --step 2 --set8 3A FF
 * @sweep 0C -8 8 --step 2 --set8 FFFC11 00
 * @sweep 0C -8 8 --step 2 --or8 FFFC11 08
 * @mutant s/kind != 6u) return/kind != 8u) return/
 * @mutant s/kind != 0u \&\& //
 * @mutant s/kind \/ 2u/kind/
 * @mutant s/FLAG_SHOWN) == 0u) {/FLAG_SHOWN) != 0u) {/
 * @mutant s/sor2_r8(rec + REC_CHOSEN) != 0u ||/sor2_r8(rec + REC_CHOSEN) == 0u ||/
 * @mutant s/FLAG_SHOWN = 0x08u/FLAG_SHOWN = 0x10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_select_mark(in->a[0]);
    return true;
}

SOR2_PARITY_ENTRY(0x007334u, call, "sor2_select_mark", 0u)
