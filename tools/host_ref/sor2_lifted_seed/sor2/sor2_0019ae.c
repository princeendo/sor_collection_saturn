/*
 * $0019AE-$0019CA: read both pads with the Z80 stopped (task 11, EXP-0050
 * batch 5). Called once a frame from the vertical blank interrupt
 * ($0004AA).
 *
 * Requests the Z80's bus ($A11100 = $100), waits for bit 0 of $A11100 to
 * clear, reads the pads ($0019CC, native, called as C) and releases the
 * bus ($A11100 = 0). Every device access goes through the bus in the
 * original's order, after the time the original spends before it
 * (nat_spend).
 *
 * Registers left as $0019CC leaves them. Condition codes: from MOVE.W #0
 * (Z set, N V C clear), X from $0019CC.
 *
 * Cycles: the original's, each pass of the wait and $0019CC included.
 */
#include "../native.h"
#include "sor2.h"

enum { Z80_BUSREQ = 0x00A11100u };

uint32_t sor2_0019ae_read_pads_z80_off(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    nat_w16(cpu, Z80_BUSREQ, 0x0100u);
    uint32_t pending = 20u; /* that MOVE.W */
    for (;;) {
        nat_spend(cpu, pending);
        const uint8_t busy = nat_r8(cpu, Z80_BUSREQ); /* BTST #0 */
        if ((busy & 0x01u) == 0u) break;
        pending = 20u + 10u; /* BTST, BNE.S taken */
    }
    nat_spend(cpu, 20u + 8u + 18u); /* BTST, BNE.S not taken, BSR */
    cpu->a[7] = sp - 4u;            /* below the BSR's return address slot */
    const uint32_t pads = sor2_0019cc_read_pads(cpu) + 16u;
    if (cpu->faulted) return 0u;
    cpu->a[7] = sp;
    nat_spend(cpu, pads);
    nat_w16(cpu, Z80_BUSREQ, 0x0000u);
    nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z);
    return 20u; /* that MOVE.W */
}
