/*
 * $01EBC0 sor2_kind30_wait_last_pair: the enemy in A2. The dispatcher
 * reads no register it leaves; work RAM and the sound requests are
 * compared. Stage $0A's branch (sound $0232, which takes the Z80
 * bus) does not replay and is unchecked.
 *
 * @every 1
 * @from 123720
 * @mutant s/set_anim(self, 0x0032u);/set_anim(self, 0x0030u);/
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/sor2_w8(END_FLAG, 0xFFu)/sor2_w8(END_FLAG, 0xFEu)/
 * @mutant s/OBJ_FLAGS_DE) | 0x10u)/OBJ_FLAGS_DE) | 0x20u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind30_wait_last_pair(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EBC0u, call, "sor2_kind30_wait_last_pair", 2u)
