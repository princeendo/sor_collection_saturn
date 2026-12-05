/*
 * $00046A sor2_main_loop: no replay can check it, so its result is the
 * host whole-game native run's (@whole-game: tests/parity/sor2_native_run.sh,
 * which tests/parity/sor2_parity.sh runs once for every such entry).
 *
 * The 68000 runs the main loop with A7 = 0: the reset vector's stack
 * pointer is 0, so the loop's JSR pushes its return address at $FFFFFFFC.
 * The reference (tools/host_ref/mdrt/replay_run.c, replay_in_wram) refuses
 * a capture whose A7 is below $E00000, which it needs to find the return
 * slot. The loop also never returns: a replay could end only at the
 * handler's first frame wait.
 *
 * The native run reaches it from sor2_reset() and runs every mode handler
 * it dispatches on the routes ($00574C, $005A42, $00670A, $00762C,
 * $0069BE, $022F34 and the VBlank modes), comparing work RAM and the VDP
 * with the lag-free reference at every frame wait.
 *
 * @whole-game
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_main_loop();
    return true;
}

SOR2_PARITY_ENTRY(0x00046Au, call, "sor2_main_loop", 0u)
