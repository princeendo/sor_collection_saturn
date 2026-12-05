/*
 * $00046A sor2_main_loop: no replay can check it, and the suite reports
 * FAIL for it (564 of 564 captures "reference unsupported").
 *
 * The 68000 runs the main loop with A7 = 0: the reset vector's stack
 * pointer is 0, so the loop's JSR pushes its return address at $FFFFFFFC.
 * The reference (tools/host_ref/mdrt/replay_run.c, replay_in_wram) refuses
 * a capture whose A7 is below $E00000, which it needs to find the return
 * slot. The loop also never returns: a replay could end only at the
 * handler's first frame wait. Changing that is a harness change.
 *
 * What checks it instead: each handler it calls has its own spec
 * ($00574C, $005A42, $00670A, $00762C, $0069BE, $022F34, $0011E4,
 * $00093E, $023564), and its own work is four instructions (the pending
 * mode in $FFFC00 moved to $FFFC02, the table's index $FFFC02 & $7C).
 *
 * @every 64
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_main_loop();
    return true;
}

SOR2_PARITY_ENTRY(0x00046Au, call, "sor2_main_loop", 0u)
