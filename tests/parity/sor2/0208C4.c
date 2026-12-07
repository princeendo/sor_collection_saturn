/*
 * $0208C4 sor2_kind58_place_links: the enemy in A2. Its callers read no register it leaves;
 * work RAM is compared.
 *
 * @every 1
 * @from 40100
 * @mutant s/- 0x00200000u/- 0x00100000u/
 * @mutant s/>> 3);/>> 2);/
 * @mutant s/sag += 4u;//
 * @mutant s/0x05600000u - x/0x05500000u - x/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind58_place_links(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0208C4u, call, "sor2_kind58_place_links", 2u)
