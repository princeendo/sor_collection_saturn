/*
 * $000208 sor2_reset: no replay can check it, and the suite reports FAIL
 * for it ("no calls captured").
 *
 *  - It runs once, at power on, before the capture tool's first frame.
 *  - Its A7 is 0 (the reset vector's stack pointer), which the reference
 *    refuses (tools/host_ref/mdrt/replay_run.c, replay_in_wram), as for
 *    the main loop $00046A it ends in.
 *  - The cartridge checksum ($000320-$000348) sums $0FFF00 words: about
 *    2,100,000 instructions, past the reference's 1,000,000 limit. The
 *    lift takes the passing path (the build checks the cartridge's
 *    SHA-256).
 *  - It copies a 38-byte stub into the Z80's RAM ($000256-$00025C), which
 *    the lift leaves to the sound driver boundary
 *    (sor2_sound_driver(0x04000C)), so the reference's device writes would
 *    differ there.
 *  - It never returns: it ends in the main loop.
 *
 * The routines it calls have their own specs ($0015F4, $00164C, $001998)
 * or are boundaries ($04000C, tests/parity/sor2_boundary.c).
 *
 * @every 1
 * @device-reads
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_reset();
    return true;
}

SOR2_PARITY_ENTRY(0x000208u, call, "sor2_reset", 0u)
