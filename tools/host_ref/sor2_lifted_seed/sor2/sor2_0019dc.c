/*
 * $0019DC: read one three-button pad (EXP-0045), and $0019CC, which reads
 * both: A5 = $FFFC08, A6 = $A10003 (port 1), $0019DC, then A6 += 2 (port
 * 2) and on into $0019DC again. Called once a frame from the vertical
 * interrupt handler.
 *
 * $0019DC, input A6 the pad's data port, A5 where its two bytes go: writes
 * TH = 0 to the port, reads Start and A (bits 4-5 of the read, kept in bits
 * 6-7), writes TH = 1, reads Up Down Left Right B C (bits 0-5), and stores
 * the buttons held (active high) at (A5)+ and the newly pressed ones (held
 * now, not before) at (A5)+. Clears $FFFC6D.
 *
 * When the two reads are equal (never on the route; the replay's device
 * reads make it happen) the original sets $FFFC6D instead: that ending
 * (ST, RTS) runs as 68000 code (nat_tail).
 *
 * The port accesses go through the bus, each at the time the original
 * makes it (nat_spend): the NOPs before the first read are part of that.
 *
 * Registers left as the original leaves them: D4.B the first read, D5.B and
 * D6.W bits 0-5 of the second (D6.B then the new presses), D7.W the buttons
 * held, A5 past the two bytes; $0019CC also sets A6 to port 2.
 *
 * Condition codes: X from LSL.B #2 (bit 6 of the first read); N Z V C from
 * CMP.B D4,D5.
 *
 * Cycles: 152 for one pad (the RTS excluded); $0019CC 8 + 12 + 18 + 152 +
 * 16 + 8 + 152.
 */
#include "../native.h"
#include "sor2.h"

enum {
    PAD_ID_FLAG = 0xFFFFFC6Du,
    PADS = 0xFFFFFC08u,
    PORT_1 = 0x00A10003u,
    SAME_READS = 0x00001A0Cu, /* ST $FC6D; RTS: never ran */
};

/* One pad, the RTS excluded; the never-ran ending runs on the interpreter. */
static uint32_t read_pad(m68k_t *cpu) {
    const uint32_t port = cpu->a[6];
    const uint32_t out = cpu->a[5];
    nat_w8(cpu, port, 0x00u);                 /* TH = 0 */
    nat_spend(cpu, 12u + 4u + 4u);            /* MOVE.B #0, NOP, NOP */
    const uint8_t first = nat_r8(cpu, port);  /* MOVE.B (A6),D7 */
    nat_spend(cpu, 8u + 4u + 10u);            /* MOVE.B, MOVE.B D7,D4, LSL.B #2 */
    nat_w8(cpu, port, 0x40u);                 /* TH = 1 */
    nat_spend(cpu, 12u + 8u);                 /* MOVE.B #$40, ANDI.W */
    const uint8_t second = nat_r8(cpu, port); /* MOVE.B (A6),D6 */
    const unsigned x = NAT_BIT(first & 0x40u, 6, 4);
    const uint8_t low = (uint8_t)(second & 0x3Fu);
    const uint8_t held = (uint8_t)~(((uint8_t)(first << 2) & 0xC0u) | low);
    const uint8_t before = nat_r8(cpu, out);
    const uint8_t pressed = (uint8_t)((before ^ held) & held);
    nat_w8(cpu, out, held);
    nat_w8(cpu, out + 1u, pressed);
    cpu->a[5] = out + 2u;
    cpu->d[4] = nat_with_b(cpu->d[4], first);
    cpu->d[5] = nat_with_b(cpu->d[5], low);
    cpu->d[6] = nat_with_w(cpu->d[6], pressed);
    cpu->d[7] = nat_with_w(cpu->d[7], held);
    nat_set_ccr(cpu, x | (nat_ccr_sub8(low, first) & ~NAT_X)); /* CMP.B D4,D5 */
    /* after the second read: ANDI.W through CMP.B (8 + 8 + 4 + 4 + 4 + 8 + 4 + 8 + 4 + 8 + 4) */
    const uint32_t rest = 64u;
    if (low == first) {
        uint32_t cycles = rest + 8u; /* BNE not taken */
        nat_tail(cpu, SAME_READS, &cycles);
        return cpu->faulted ? 0u : cycles;
    }
    nat_w8(cpu, PAD_ID_FLAG, 0x00u);
    return rest + 10u + 16u; /* BNE, SF */
}

uint32_t sor2_0019dc_read_pad(m68k_t *cpu) {
    return read_pad(cpu);
}

uint32_t sor2_0019cc_read_pads(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    cpu->a[5] = PADS;
    cpu->a[6] = PORT_1;
    nat_spend(cpu, 8u + 12u + 18u); /* LEA, LEA, BSR */
    cpu->a[7] = sp - 4u;            /* the original's frame: its return address slot */
    uint32_t cycles = read_pad(cpu);
    cpu->a[7] = sp;
    if (cpu->faulted) return 0u;
    cpu->a[6] += 2u;
    nat_spend(cpu, cycles + 16u + 8u); /* the first pad, its RTS, ADDQ.W #2,A6 */
    return read_pad(cpu);
}
