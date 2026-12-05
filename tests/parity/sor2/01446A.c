/*
 * $01446A sor2_kind12_start_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, table $014426 state $14), which reads no register
 * it leaves.
 *
 * @every 1
 * @sweep CE 0 3 --set8 CE 00 --set8 CF 00
 * @sweep CE 0 0 --set8 CE 01 --set8 CF 02
 * @sweep DF 0 0 --set8 DF 07
 * @sweep DF 0 0 --set8 DF 0C
 * @mutant s/level > 7u) level = 7u/level > 6u) level = 6u/
 * @mutant s/ODDS_RECORDS = 0x0144CAu/ODDS_RECORDS = 0x0144CCu/
 * @mutant s/how == 2u ? PALETTE_B/how == 3u ? PALETTE_B/
 * @mutant s/0x0B0C0000u/0x0B0D0000u/
 * @mutant s/(uint8_t)sor2_r16(self + OBJ_MOVE)/(uint8_t)(sor2_r16(self + OBJ_MOVE) >> 8)/
 * @mutant s/set8(self + OBJ_FLAGS_DE, 0x08u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind12_start_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01446Au, call, "sor2_kind12_start_state", 2u)
