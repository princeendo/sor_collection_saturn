/*
 * $01A65E sor2_kind32_carry_state: the enemy in A2, from the enemy
 * dispatcher ($00DDE6, kind $20's table $0199C0), which reads no register
 * it leaves.
 *
 * @route 1p-brawl
 * @from 28550
 * @every 1
 * @sweep 5E -2 2 --set8 5E FF --set8 5F 88 --set8 2E 00 --set8 2F 00 --set8 30 00 --set8 31 00
 * @mutant s/< -0x78/< -0x77/
 * @mutant s/vz + 0x8000u/vz + 0x4000u/
 * @mutant s/+ 2u));/+ 1u));/
 * @mutant s/== 0u) vx = 0u - vx;/!= 0u) vx = 0u - vx;/
 * @mutant s/sor2_w16(other + OBJ_DAMAGE, 0x20u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind32_carry_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A65Eu, call, "sor2_kind32_carry_state", 2u)
