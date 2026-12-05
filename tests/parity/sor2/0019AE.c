/*
 * $0019AE sor2_read_pads_z80_off: no inputs. Its caller (the VBlank
 * handler at $0004AA) reads no register it leaves; work RAM and the bus
 * request, grant polls and pad accesses, in order, are compared. The
 * synthetic grant bit is set on some polls, so the wait loops.
 *
 * @every 272
 * @device-reads
 * @mutant s/Z80_BUSREQ, 0x0100u, 2u/Z80_BUSREQ, 0x0101u, 2u/
 * @mutant s/\& 0x01u) != 0u)/\& 0x02u) != 0u)/
 * @mutant s/    z80_bus_release();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_read_pads_z80_off();
    return true;
}

SOR2_PARITY_ENTRY(0x0019AEu, call, "sor2_read_pads_z80_off", 5u)
