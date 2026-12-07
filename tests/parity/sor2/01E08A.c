/*
 * $01E08A sor2_kind44_spread_state: kind $2C in A2, from its state table
 * (the pass reads no register it leaves); work RAM is compared. Sound
 * $0441 (a probe's hit) may read the Z80 bus in the driver; those
 * captures replay like the rest.
 *
 * @route 2p-ms-air
 * @from 111000
 * @every 1
 * @sweep D0 0 20 --set8 D0 00 --set8 D1 00 --max 2
 * @mutant s/if (n <= 9u) {/if (n <= 8u) {/
 * @mutant s/} else if (n <= 0x13u) {/} else if (n <= 0x12u) {/
 * @mutant s/(9u - n) << 1/(10u - n) << 1/
 * @mutant s/(n - 0x0Au) << 1/(n - 0x09u) << 1/
 * @mutant s/(w \/ 0x128u)/(w \/ 0x100u)/
 * @mutant s/(0x50u - q - 0x0Au)/(0x50u - q - 0x0Bu)/
 * @mutant s/(d >> 2)/(d >> 1)/
 * @mutant s/sor2_free_slot_chain(self);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind44_spread_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01E08Au, call, "sor2_kind44_spread_state", 2u)
