/*
 * $016DD6 sor2_kind18_walk_chain: the enemy in A2. The dispatcher reads
 * no register it leaves; work RAM and the sound requests are compared.
 * The cry (sound $0221) takes the Z80 bus and does not replay. No
 * capture reaches the lunge set-up's move value, the stand-off or the
 * state $16 hand-off with a replay that finishes: those are unchecked.
 *
 * @every 1
 * @unreplayable
 * @from 52410
 * @mutant s/t.dist > 0x00B8u/t.dist > 0x00A8u/
 * @mutant s/t->dy <= 6u/t->dy <= 5u/
 * @mutant s/walk_step(self, 0x0002u)/walk_step(self, 0x0004u)/
 * @mutant s/set_anim(self, 0x0038u);/set_anim(self, 0x0036u);/
 * @mutant s/EFFECT_BASE) >> 5)/EFFECT_BASE) >> 4)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind18_walk_chain(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x016DD6u, call, "sor2_kind18_walk_chain", 2u)
