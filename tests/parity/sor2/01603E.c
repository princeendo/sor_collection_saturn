/*
 * $01603E sor2_electra_jump: Electra in A2 and the pass's D3.B,
 * from her state table (the pass reads nothing it leaves); work RAM is
 * compared.
 * Hits on a player request a $02xx sound, which polls the Z80 bus in
 * the driver; those captures replay like the rest.
 *
 * @every 3
 * @mutant s/rise + 0x5000u/rise + 0x4000u/
 * @mutant s/0xFFFA0000u/0xFFFB0000u/
 * @mutant s/keep = 0x00020000u/keep = 0x00030000u/
 * @mutant s/frame == 3u/frame == 4u/
 * @mutant /^void sor2_electra_jump/,/^}/s/sor2_enemy_hit_test(self, d3);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_jump(in->a[2], (uint8_t)in->d[3]);
    return true;
}

SOR2_PARITY_ENTRY(0x01603Eu, call, "sor2_electra_jump", 2u)
