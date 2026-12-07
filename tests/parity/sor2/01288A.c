/*
 * $01288A sor2_kind36_wait_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $24's table $011DB0), which reads no register
 * it leaves.
 *
 * @from 74590
 * @every 1
 * @sweep 20 140 148 --set8 20 01 --set8 21 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --max 16
 * @sweep 20 -148 -140 --set8 20 01 --set8 21 00 --set8 FFEF20 01 --set8 FFEF21 00 --set8 FFF020 01 --set8 FFF021 00 --max 16
 * @mutant s/t.dx > 0x90u/t.dx > 0x8Fu/
 * @mutant s/or8(self + OBJ_FLAGS_49, 0x80u);//
 * @mutant s/clear8(self + OBJ_FLAGS_DE, 0x01u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind36_wait_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01288Au, call, "sor2_kind36_wait_state", 2u)
