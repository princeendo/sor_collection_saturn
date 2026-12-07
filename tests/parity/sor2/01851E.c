/*
 * $01851E sor2_kind1a_setup_state: kind $1A in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. The
 * sweeps force each start (+$CE's low byte 0-3, and 4) and levels past
 * 10. Start 3's state $26 is overwritten by the lunge's $1E, so it has
 * no mutant of its own.
 *
 * @from 21000
 * @every 1
 * @unreplayable
 * @sweep CE 0 4 --set8 CE 00 --set8 CF 00 --max 16
 * @sweep FFFC22 0 0 --set8 DF 0C --max 8
 * @mutant s/if (level > 10u) level = 10u;/if (level > 9u) level = 9u;/
 * @mutant s/(uint32_t)level \* 32u/(uint32_t)level * 16u/
 * @mutant s/set_state(self, 0x0022u, 0x0008u);/set_state(self, 0x0022u, 0x000Au);/
 * @mutant s/drop_in(self, 0x0024u);/drop_in(self, 0x0026u);/
 * @mutant s/HIGH_UP = 0xFF000000u/HIGH_UP = 0xFF800000u/
 * @mutant s/const uint8_t start = sor2_r8(self + OBJ_START + 1u);/const uint8_t start = sor2_r8(self + OBJ_START);/
 * @mutant s/    lunge_start(self);/    sor2_kind1a_lunge_check(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind1a_setup_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01851Eu, call, "sor2_kind1a_setup_state", 2u)
