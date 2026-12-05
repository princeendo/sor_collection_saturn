/*
 * $023776 sor2_story_cycle_colour: no register inputs. $023828 reads the
 * A0 it leaves (compared) and A1, always $FFEC20 (set here, not
 * returned); the dispatcher that jumps here reads nothing. Work RAM is
 * compared.
 *
 * @every 1
 * @mutant s/CYCLE_FRAMES = 8u/CYCLE_FRAMES = 9u/
 * @mutant s/if ((int16_t)next < 0)/if ((int16_t)next <= 0)/
 * @mutant s/(uint16_t)(index \* 8u)/(uint16_t)(next * 8u)/
 * @mutant s/return entry + 2u;/return entry;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    return sor2_story_cycle_colour() == ref->end.a[0];
}

SOR2_PARITY_ENTRY(0x023776u, call, "sor2_story_cycle_colour", 0u)
