/*
 * $01A376 sor2_kind20_hop: the enemy in A2 and the dispatcher's D3.B,
 * from the enemy dispatcher ($00DDE6, table $0199C0 state $20), which
 * reads no register it leaves; work RAM is compared. Captures through
 * the attack test's sound request (which polls the Z80 bus in the
 * driver) replay like the rest.
 *
 * @every 1
 * @from 25100
 * @sweep FFFC22 0 0 --or8 4A 01 --max 32
 * @mutant s/OBJ_SPEED_X) + dx/OBJ_SPEED_X) - dx/
 * @mutant s/OBJ_MOVE_D0, 0x14u/OBJ_MOVE_D0, 0x15u/
 * @mutant s/0x00070000u/0x00060000u/
 * @mutant s/- 0x00010000u/- 0x00020000u/
 * @mutant s/sor2_w16(self + OBJ_OFFSET_Y, 0xFFFFu);//
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/SPEED_Z) + 0x8000u/SPEED_Z) + 0x8001u/
 * @mutant /^void sor2_kind20_hop/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind20_hop(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01A376u, call, "sor2_kind20_hop", 2u)
