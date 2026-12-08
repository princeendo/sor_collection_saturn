/*
 * $00191C sor2_upload_palette: no inputs. Its caller (the VBlank handler
 * at $00054C) reads no register it leaves; work RAM, the version read and
 * the bus and VDP port accesses, in order, are compared. On the route
 * $FFFC4B is always set here (the handler sets it at $0004A6 before the
 * call); the sweep clears it. The synthetic version byte has bit 6 set on
 * some captures (the PAL delay, which has no effect but D7).
 *
 * @every 272
 * @device-reads
 * @sweep FFFC22 0 0 --set8 FFFC4B 00
 * @mutant s/if (sor2_r8(PALETTE_DIRTY) == 0u) return;//
 * @mutant s/sor2_w8(PALETTE_DIRTY, 0u);//
 * @mutant s/(void)sor2_dev_read(IO_VERSION, 1u);//
 * @mutant s/0xC000u, 0x0080u, 0xC0000000u/0xC000u, 0x0081u, 0xC0000000u/
 * @mutant s/0x94009340u/0x94009320u/
 * @mutant s/0x977Fu, cmd_hi/0x977Eu, cmd_hi/
 * @mutant s/cmd, sor2_r16(first));/cmd, sor2_r16(first + 2u));/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)ref;
    sor2_upload_palette();
    return true;
}

SOR2_PARITY_ENTRY(0x00191Cu, call, "sor2_upload_palette", 5u)
