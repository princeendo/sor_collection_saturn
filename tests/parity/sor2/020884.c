/*
 * $020884 sor2_kind58_add_link: the previous link in A1, the enemy in A2. The next call
 * reads A1 (compared); work RAM is compared.
 *
 * @every 1
 * @from 40100
 * @mutant s/>> 5));/>> 4));/
 * @mutant s/0x003Au);/0x003Bu);/
 * @mutant s/sor2_w8(slot + OBJ_SLOT, 0xFFu);/sor2_w8(slot + OBJ_SLOT, 0x00u);/
 * @mutant s/0x001Cu);/0x001Du);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor2_kind58_add_link(in->a[1], in->a[2]) == ref->end.a[1];
}

SOR2_PARITY_ENTRY(0x020884u, call, "sor2_kind58_add_link", 2u)
