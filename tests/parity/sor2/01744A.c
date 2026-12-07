/*
 * $01744A sor2_kind24_lurk: the object in A2. Its dispatcher reads no register it leaves; work RAM is compared.
 * Calls that end in sound request $043D and that no replay finishes
 * are skipped (@unreplayable).
 *
 * @from 64700
 * @unreplayable
 * @every 2
 * @sweep 20 -2048 -2048
 * @sweep 20 -160 160 --step 4
 * @sweep 20 -640 640 --step 2 --max 32
 * @mutant s/t.dx > 0x40u)/t.dx > 0x48u)/
 * @mutant s/if (screen_x(self) >= 0) {/if (screen_x(self) >= 8) {/
 * @mutant s/(uint16_t)(t.dirs \& 1u)/(uint16_t)(~t.dirs \& 1u)/
 * @mutant s/0x2Au);/0x2Cu);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind24_lurk(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01744Au, call, "sor2_kind24_lurk", 2u)
