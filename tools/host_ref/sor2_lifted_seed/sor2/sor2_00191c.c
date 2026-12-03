/*
 * $00191C-$001996: upload the palette to the VDP's colour RAM when it has
 * changed (task 11, EXP-0050 batch 5). Called once a frame from the
 * vertical blank interrupt ($00054C).
 *
 * When the byte at $FFFC4B is zero it returns at once. Otherwise it clears
 * the byte; on a PAL console (bit 6 of the version register $A10001) it
 * waits first (a DBF loop at $001932, never taken on the route: continued
 * as 68000 code from there, nat_tail). Then, with interrupts masked (SR
 * saved on the stack and restored at the end) and the Z80's bus requested
 * ($A11100, waiting for bit 0 to clear): VDP register 1 = the word at
 * $FFFDF6 with bit 4 (DMA) set; a DMA of $40 words from $FFEC00 to colour
 * RAM 0 (length, source, then the command, its second word written from the
 * stack); register 1 back to $FFFDF6; colour 0 written again from
 * $FFEC00 through the data port; the Z80's bus released.
 *
 * Every device access goes through the bus in the original's order, after
 * the time the original spends before it (nat_spend).
 *
 * Registers left as the original leaves them: D4 = its high word, the word
 * at $FFFDF6 with bit 4 set; A4 = $C00004. SR restored from the stack as
 * saved: the CCR from TST.B $FFFC4B (N, V C clear) and BTST #6 (Z set), X
 * as on entry; when $FFFC4B is zero, from TST.B (Z set, N V C clear). The saved SR word and the $0080 command word
 * are left below the return address slot, where the original pushed them.
 *
 * Cycles: the original's per path, each pass of the Z80 wait included.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PAL_WAIT = 0x00001932u, /* MOVE.W #$6EE,D7; DBF (never ran) */
    PALETTE_DIRTY = 0xFFFFFC4Bu,
    REG1 = 0xFFFFFDF6u,
    PALETTE = 0xFFFFEC00u,
    VERSION = 0x00A10001u,
    Z80_BUSREQ = 0x00A11100u,
    VDP_DATA = 0x00C00000u,
    VDP_CONTROL = 0x00C00004u,
};

uint32_t sor2_00191c_palette_dma(m68k_t *cpu) {
    uint8_t *const ram = nat_wram(cpu);
    if (ram == 0) return nat_fault(cpu);
    const uint8_t dirty = nat_ram_r8(ram, PALETTE_DIRTY);
    if (dirty == 0u) {
        nat_set_ccr(cpu, (nat_ccr(cpu) & NAT_X) | NAT_Z); /* TST.B */
        return 12u + 10u;                                  /* TST.B, BEQ.W taken */
    }
    nat_ram_w8(ram, PALETTE_DIRTY, 0x00u); /* SF */
    nat_spend(cpu, 12u + 12u + 16u);       /* TST.B, BEQ.W, SF */
    const uint8_t version = nat_r8(cpu, VERSION);
    /* TST.B's N (V C clear), then BTST #6's Z */
    const unsigned ccr = (nat_ccr(cpu) & NAT_X) | nat_ccr_nz8(dirty);
    uint32_t pending = 20u; /* BTST #6 */
    if ((version & 0x40u) != 0u) {
        nat_set_ccr(cpu, ccr & ~NAT_Z);
        pending += 8u; /* BEQ.S not taken */
        nat_tail(cpu, PAL_WAIT, &pending);
        return cpu->faulted ? 0u : pending;
    }
    nat_set_ccr(cpu, ccr | NAT_Z);
    const uint32_t sp = cpu->a[7];
    nat_ram_w16(ram, sp - 6u, cpu->sr); /* MOVE SR,-(A7) below the return address slot */
    nat_spend(cpu, pending + 10u + 14u + 20u); /* BEQ.S taken, MOVE SR, ORI #$700,SR */
    nat_w16(cpu, Z80_BUSREQ, 0x0100u);
    pending = 20u;
    for (;;) {
        nat_spend(cpu, pending);
        const uint8_t busy = nat_r8(cpu, Z80_BUSREQ); /* BTST #0 */
        if ((busy & 0x01u) == 0u) break;
        pending = 20u + 10u; /* BTST, BNE taken */
    }
    const uint16_t reg1 = nat_ram_r16(ram, REG1);
    cpu->d[4] = nat_with_w(cpu->d[4], reg1) | 0x10u; /* MOVE.W, BSET #4 */
    cpu->a[4] = VDP_CONTROL;
    nat_spend(cpu, 20u + 8u + 12u + 12u + 10u); /* BTST, BNE not taken, LEA, MOVE.W, BSET */
    nat_w16(cpu, VDP_CONTROL, (uint16_t)cpu->d[4]);
    nat_spend(cpu, 8u);
    nat_w32(cpu, VDP_CONTROL, 0x94009340u); /* DMA length $0040 words */
    nat_spend(cpu, 20u);
    nat_w32(cpu, VDP_CONTROL, 0x96F69500u); /* source $FFEC00 */
    nat_spend(cpu, 20u);
    nat_w16(cpu, VDP_CONTROL, 0x977Fu);
    nat_spend(cpu, 12u);
    nat_w16(cpu, VDP_CONTROL, 0xC000u); /* colour RAM 0, DMA */
    nat_ram_w16(ram, sp - 8u, 0x0080u); /* MOVE.W #$80,-(A7) */
    nat_spend(cpu, 12u + 12u);
    nat_w16(cpu, VDP_CONTROL, 0x0080u); /* MOVE.W (A7)+,(A4): starts the DMA */
    nat_spend(cpu, 12u);
    nat_w16(cpu, VDP_CONTROL, nat_ram_r16(ram, REG1));
    nat_spend(cpu, 16u);
    nat_w32(cpu, VDP_CONTROL, 0xC0000000u);
    nat_spend(cpu, 20u);
    nat_w16(cpu, VDP_DATA, nat_ram_r16(ram, PALETTE));
    nat_spend(cpu, 20u);
    nat_w16(cpu, Z80_BUSREQ, 0x0000u);
    return 20u + 16u; /* that MOVE.W, MOVE (A7)+,SR */
}
