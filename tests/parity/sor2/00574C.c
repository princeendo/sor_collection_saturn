/*
 * $00574C sor2_logo_screen: no inputs (a main-loop mode handler); its
 * caller reads no register it leaves. Work RAM and the port writes are
 * compared up to the first frame wait: the first call waits before its
 * set-up, a later call after the colour cycle, so the set-up, the timer
 * and the region check after those waits are not replayed here.
 * Checked once out of the suite, before D-118, with captures at the
 * points after the waits ($005764, $005792, $005894): the timer and the
 * region check passed; the set-up matched up to its sound request 0,
 * where the reference stopped at the driver's Z80 bus read. Device
 * reads are now answered (D-118), so that request replays like any
 * other, but these replays stop at the first frame wait before it.
 * Running through the waits is not done here: the synthetic version
 * byte can answer a PAL or Japanese console, and the lockout then waits
 * forever.
 *
 * @from 0
 * @every 1
 * @mutant s/(uint8_t)(now | 0x80u)/(uint8_t)(now | 0x40u)/
 * @mutant s/if ((now \& 0x80u) == 0u) {/if ((now \& 0x80u) != 0u) {/
 * @mutant s/    sor2_logo_cycle();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_logo_screen();
    return true;
}

SOR2_PARITY_ENTRY(0x00574Cu, call, "sor2_logo_screen", 0u)
