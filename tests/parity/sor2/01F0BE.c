/*
 * $01F0BE sor2_kind30_debris_state: kind $30's state $2A handler, from
 * the enemy dispatcher ($00DDE6, table $01E674), which reads no register
 * it leaves (A2 is kept). The debris records and slots are compared
 * through work RAM. The sweep gives two slots states 0 and 3, which
 * move nothing.
 *
 * @from 123700
 * @every 10
 * @sweep FFFC22 0 0 --set8 FFFA60 00 --set8 FFFA61 00 --set8 FFFA80 00 --set8 FFFA81 03
 * @mutant s/DEBRIS_COUNT = 13u/DEBRIS_COUNT = 12u/
 * @mutant s/if (state == 1u)/if (state == 3u)/
 * @mutant s/else if (state == 2u)/else if (state != 1u)/
 * @mutant s/sor2_debris_step_heavy(rec, slot);/sor2_debris_step_light(rec, slot);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor2_kind30_debris_state();
    return true;
}

SOR2_PARITY_ENTRY(0x01F0BEu, call, "sor2_kind30_debris_state", 2u)
