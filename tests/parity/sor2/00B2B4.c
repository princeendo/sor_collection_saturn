/*
 * $00B2B4 sor2_special_attack_state_b2b4: the player in A2, from the player
 * state dispatch ($00B47A, $00B516), with its D3.B; the dispatch reads no
 * register it leaves; work RAM is compared. A hit's sound ($02xx from
 * $004CBE) reads the Z80 bus; those captures replay and are compared
 * since 2026-12-07. The sweeps also set +$49 bit 1 and +$A6 to check
 * what follows a hit.
 *
 * @route 2p-ms-air
 * @from 2800
 * @every 15
 * @sweep 18 -2 2 --set8 4A 00
 * @sweep 18 0 0 --set8 4A 00 --or8 49 02
 * @sweep 18 -1 1 --set8 4A 00 --or8 1E 01 --set8 A6 FF
 * @sweep 18 -1 1 --set8 4A 00 --or8 1E 01 --set8 A6 00 --set8 5F 01
 * @sweep 18 -1 1 --set8 4A 01
 * @mutant s/HEALTH_COST = 8u/HEALTH_COST = 7u/
 * @mutant s/(freeze - 1u)/(freeze - 2u)/
 * @mutant s/sor2_w8(self + OBJ_COST, 0xFFu);//
 * @mutant s/sor2_w8(self + OBJ_9E, 0u);//
 * @mutant s/OBJ_FLAGS_49) \& 0x02u/OBJ_FLAGS_49) \& 0x08u/
 * @mutant s/sor2_w32(self + OBJ_HEIGHT, 0u);//
 * @mutant s/| 0x80u));/| 0x00u));/
 * @mutant s/sor2_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_special_attack_state_b2b4(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x00B2B4u, call, "sor2_special_attack_state_b2b4", 2u)
