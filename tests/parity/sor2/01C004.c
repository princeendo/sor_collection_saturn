/*
 * $01C004 sor2_kind22_fall: the enemy in A2, the dispatcher's D3.B. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 * Hit sounds that reach the Z80 ($02xx, which poll its bus in the
 * driver) replay like the rest.
 *
 * @every 1
 * @from 72900
 * @sweep FFFC22 0 0 --set8 4A 02
 * @mutant s/stop - 1u/stop - 2u/
 * @mutant s/vz + GRAVITY/vz + 0x00003000u/
 * @mutant s/0x003Eu/0x003Cu/
 * @mutant s/sor2_r16(self + OBJ_FRAME) == 4u/sor2_r16(self + OBJ_FRAME) == 3u/
 * @mutant /^void sor2_kind22_fall/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind22_fall(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01C004u, call, "sor2_kind22_fall", 2u)
