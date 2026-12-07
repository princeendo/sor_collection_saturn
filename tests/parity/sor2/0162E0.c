/*
 * $0162E0 sor2_electra_return: Electra in A2. The dispatcher reads no
 * register it leaves; work RAM and the sound request's writes are
 * compared.
 *
 * The sweeps move her X +$20 off the screen's left and across the
 * players' reach ($40), one pixel a step near it; and with no player in
 * play (the count +$DC run out, the players' states cleared), on and off
 * the screen.
 *
 * Coming back in ends in sound request $0208, which takes the Z80 bus:
 * no replay finishes it (@unreplayable), so that path has no check and
 * no mutant (the facing from $00F234's bits, animation $32, state $1E,
 * the speeds, +$0A bit 7). The mutants check the choice to wait: a
 * reach of $50 sends replays that wait into the unchecked path, which
 * then differs.
 *
 * @unreplayable
 * @every 1
 * @from 97300
 * @sweep 20 -512 512 --step 16 --max 32
 * @sweep 20 -80 80 --max 8
 * @sweep 20 -512 0 --step 128 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @sweep 20 0 512 --step 128 --set8 DC 00 --set8 DD 00 --set8 FFEF00 00 --set8 FFEF01 00 --set8 FFF000 00 --set8 FFF001 00
 * @mutant s/if (x >= 0) {/if (x >= 1) {/
 * @mutant s/t.dx > 0x40u/t.dx > 0x50u/
 * @mutant s/| 0x10u));/| 0x20u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_electra_return(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0162E0u, call, "sor2_electra_return", 2u)
