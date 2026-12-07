/*
 * $0183C6 sor2_kind22_count_to_3a: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $01751C state $38), which reads no register
 * it leaves; work RAM and the sound requests are compared.
 *
 * @from 42200
 * @every 1
 * @sweep D2 1 1 --set8 D0 00 --set8 D1 01
 * @mutant s/sor2_w16(self + OBJ_STATE, 0x3Au);/sor2_w16(self + OBJ_STATE, 0x3Cu);/
 * @mutant s/sor2_w16(self + OBJ_D2, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_count_to_3a(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0183C6u, call, "sor2_kind22_count_to_3a", 2u)
