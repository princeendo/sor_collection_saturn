/*
 * $01823E sor2_kind22_jump_attack: the enemy in A2 and the dispatcher's
 * D3.B, from the enemy dispatcher ($00DDE6, table $01751C state $30),
 * which reads no register it leaves; work RAM is compared. The frame
 * sweeps make some attack tests land, and the reference cannot finish
 * their sound requests inside the driver (@unreplayable).
 *
 * @every 1
 * @from 42400
 * @unreplayable
 * @sweep FFFC22 0 0 --or8 4A 01 --max 32
 * @sweep 18 -6 6 --max 64
 * @sweep 18 -6 6 --set8 16 00 --set8 17 01 --max 64
 * @mutant s/frame >= 6u \&\& frame <= 10u/frame >= 7u \&\& frame <= 10u/
 * @mutant s/frame == 4u || frame == 5u/frame == 4u/
 * @mutant s/0x0001C000u/0x0001D000u/
 * @mutant s/vz + 0x3000u/vz + 0x2000u/
 * @mutant s/frame != 0x0Bu/frame != 0x0Cu/
 * @mutant s/OBJ_FACING) \& 0x01u) != 0u) return;/OBJ_FACING) \& 0x01u) == 0u) return;/
 * @mutant s/(uint8_t)(wait - 1u)/(uint8_t)(wait - 2u)/
 * @mutant s/sor2_enemy_hit_test(self, d3);/(void)d3;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_jump_attack(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01823Eu, call, "sor2_kind22_jump_attack", 2u)
