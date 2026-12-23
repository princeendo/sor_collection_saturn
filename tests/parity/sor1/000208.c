/*
 * $000208 sor1_reset: no replay can check it, so its result is the host whole-game native run's
 * (@whole-game: tests/parity/sor1_native_run.sh).
 *
 *  - It runs once, at power on, before the capture tool's first frame.
 *  - It never returns: it ends in the main loop ($0003A2-$0003B8).
 *  - The cartridge checksum ($00032A-$00034A) is past the reference's instruction limit. The lift
 *    takes the passing path: the build checks the cartridge's SHA-256.
 *
 * The native run starts at sor1_reset() and compares work RAM and the VDP with the reference at
 * every frame wait. It cannot see the 40 bytes for the Z80's RAM ($000258) that the lift leaves
 * out, the red screen of a wrong checksum ($000412), or a soft reset: a port's control register
 * set at $00020E, or bit 6 of $A1000D set at $000328, which keeps $FFFF40-$FFFFFF.
 *
 * @whole-game
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor1_reset();
    return true;
}

SOR1_PARITY_ENTRY(0x000208u, call, "sor1_reset", 0u)
