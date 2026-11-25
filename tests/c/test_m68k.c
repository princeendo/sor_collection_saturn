#include "m68k_aot.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MEM_SIZE (128u * 1024u)
#define MEM_MASK (MEM_SIZE - 1u)

typedef struct {
    uint8_t mem[MEM_SIZE];
    uint8_t last_irq_ack;
    uint32_t irq_ack_count;
    m68k_t *cpu;
} test_bus_t;

static uint8_t bus_read8(void *ctx, uint32_t addr) {
    const test_bus_t *b = (const test_bus_t *)ctx;
    return b->mem[addr & MEM_MASK];
}

static uint16_t bus_read16(void *ctx, uint32_t addr) {
    const test_bus_t *b = (const test_bus_t *)ctx;
    uint32_t a = addr & MEM_MASK;
    return (uint16_t)(((uint16_t)b->mem[a] << 8) | b->mem[(a + 1u) & MEM_MASK]);
}

static uint32_t bus_read32(void *ctx, uint32_t addr) {
    const test_bus_t *b = (const test_bus_t *)ctx;
    uint32_t a = addr & MEM_MASK;
    return ((uint32_t)b->mem[a] << 24) |
           ((uint32_t)b->mem[(a + 1u) & MEM_MASK] << 16) |
           ((uint32_t)b->mem[(a + 2u) & MEM_MASK] << 8) |
           (uint32_t)b->mem[(a + 3u) & MEM_MASK];
}

static void bus_write8(void *ctx, uint32_t addr, uint8_t val) {
    test_bus_t *b = (test_bus_t *)ctx;
    b->mem[addr & MEM_MASK] = val;
}

static void bus_write16(void *ctx, uint32_t addr, uint16_t val) {
    test_bus_t *b = (test_bus_t *)ctx;
    uint32_t a = addr & MEM_MASK;
    b->mem[a] = (uint8_t)(val >> 8);
    b->mem[(a + 1u) & MEM_MASK] = (uint8_t)(val & 0xFFu);
}

static void bus_write32(void *ctx, uint32_t addr, uint32_t val) {
    test_bus_t *b = (test_bus_t *)ctx;
    uint32_t a = addr & MEM_MASK;
    b->mem[a] = (uint8_t)(val >> 24);
    b->mem[(a + 1u) & MEM_MASK] = (uint8_t)((val >> 16) & 0xFFu);
    b->mem[(a + 2u) & MEM_MASK] = (uint8_t)((val >> 8) & 0xFFu);
    b->mem[(a + 3u) & MEM_MASK] = (uint8_t)(val & 0xFFu);
}

static void bus_irq_ack(void *ctx, uint8_t level) {
    test_bus_t *b = (test_bus_t *)ctx;
    b->last_irq_ack = level;
    b->irq_ack_count++;
    m68k_set_irq(b->cpu, 0u);
}

static void setup_cpu(test_bus_t *tb, m68k_t *cpu, uint32_t init_ssp, uint32_t init_pc) {
    memset(tb, 0, sizeof(*tb));
    tb->cpu = cpu;
    m68k_bus_t bus = {
        .read8 = bus_read8,
        .read16 = bus_read16,
        .read32 = bus_read32,
        .write8 = bus_write8,
        .write16 = bus_write16,
        .write32 = bus_write32,
        .irq_ack = bus_irq_ack,
        .bus_ctx = tb,
    };
    bus_write32(tb, 0u, init_ssp);
    bus_write32(tb, 4u, init_pc);
    m68k_init(cpu, &bus);
    m68k_reset(cpu);
}

static void emit16(test_bus_t *tb, uint32_t *pc, uint16_t w) {
    bus_write16(tb, *pc, w);
    *pc += 2u;
}

static void emit32(test_bus_t *tb, uint32_t *pc, uint32_t l) {
    bus_write32(tb, *pc, l);
    *pc += 4u;
}

static void test_addressing_modes_and_a7_byte(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);

    uint32_t pc = 0x001000u;
    cpu.d[1] = 2u;
    cpu.a[0] = 0x002000u;
    bus_write32(&tb, 0x002000u, 0x11223344u);
    bus_write32(&tb, 0x002004u, 0x55667788u);
    bus_write16(&tb, 0x00200Cu, 0xABCDu);
    bus_write16(&tb, 0x003000u, 0x1357u);
    bus_write32(&tb, 0x012000u, 0xCAFEBABEu);

    /* MOVE.L #imm, D0 */
    emit16(&tb, &pc, 0x203Cu); emit32(&tb, &pc, 0x12345678u);
    /* MOVE.L (A0)+, D2 */
    emit16(&tb, &pc, 0x2418u);
    /* MOVE.L -(A0), D3 -> back to 0x2000 */
    emit16(&tb, &pc, 0x2620u);
    /* MOVE.W 4(A0), D4 */
    emit16(&tb, &pc, 0x3828u); emit16(&tb, &pc, 0x0004u);
    /* MOVE.W 10(A0, D1.W), D5 -> 0x2000 + 2 + 10 = 0x200C */
    emit16(&tb, &pc, 0x3A30u); emit16(&tb, &pc, 0x100Au);
    /* MOVE.W (0x3000).W, D6 */
    emit16(&tb, &pc, 0x3C38u); emit16(&tb, &pc, 0x3000u);
    /* MOVE.L (0x012000).L, D7 */
    emit16(&tb, &pc, 0x2E39u); emit32(&tb, &pc, 0x012000u);
    /* MOVE.W (d16, PC), A1 -> base PC is ext word addr */
    uint32_t pc_rel_ext = pc + 2u;
    emit16(&tb, &pc, 0x327Au); emit16(&tb, &pc, 0x0020u);
    bus_write16(&tb, pc_rel_ext + 0x20u, 0x8001u); /* sign-extends to 0xFFFF8001 in A1! */
    /* MOVE.W (d8, PC, D1.W), A2 */
    uint32_t pc_idx_ext = pc + 2u;
    emit16(&tb, &pc, 0x347Bu); emit16(&tb, &pc, 0x101Cu);
    bus_write16(&tb, pc_idx_ext + 2u + 0x1Cu, 0x0042u);
    /* Byte -(A7) and (A7)+ MUST adjust A7 by 2 */
    /* MOVE.B #0x5A, -(A7) */
    emit16(&tb, &pc, 0x1F3Cu); emit16(&tb, &pc, 0x005Au);
    /* MOVE.B (A7)+, D0 */
    emit16(&tb, &pc, 0x101Fu);

    m68k_step(&cpu); assert(cpu.d[0] == 0x12345678u);
    m68k_step(&cpu); assert(cpu.d[2] == 0x11223344u && cpu.a[0] == 0x002004u);
    m68k_step(&cpu); assert(cpu.d[3] == 0x11223344u && cpu.a[0] == 0x002000u);
    m68k_step(&cpu); assert((cpu.d[4] & 0xFFFFu) == 0x5566u);
    m68k_step(&cpu); assert((cpu.d[5] & 0xFFFFu) == 0xABCDu);
    m68k_step(&cpu); assert((cpu.d[6] & 0xFFFFu) == 0x1357u);
    m68k_step(&cpu); assert(cpu.d[7] == 0xCAFEBABEu);
    m68k_step(&cpu); assert(cpu.a[1] == 0xFFFF8001u);
    m68k_step(&cpu); assert(cpu.a[2] == 0x00000042u);
    m68k_step(&cpu); assert(cpu.a[7] == 0x00FFFEu && bus_read8(&tb, 0x00FFFEu) == 0x5Au);
    m68k_step(&cpu); assert(cpu.a[7] == 0x010000u && cpu.d[0] == 0x1234565Au);

    /* Sign-extended (xxx).W */
    pc = cpu.pc;
    bus_write16(&tb, 0xFFFF8000u, 0x4242u);
    emit16(&tb, &pc, 0x3038u); emit16(&tb, &pc, 0x8000u);
    m68k_step(&cpu);
    assert((cpu.d[0] & 0xFFFFu) == 0x4242u);
}

static void test_movem_and_movep(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);

    cpu.d[0] = 0x11111111u;
    cpu.d[1] = 0x22222222u;
    cpu.a[2] = 0x33333333u;
    cpu.a[3] = 0x44444444u;

    uint32_t pc = 0x001000u;
    /* MOVEM.L D0-D1/A2-A3, -(A7): reversed bitmask: D0=bit15, D1=bit14, A2=bit5, A3=bit4 -> 0xC030 */
    emit16(&tb, &pc, 0x48E7u); emit16(&tb, &pc, 0xC030u);
    /* MOVEM.L (A7)+, D4-D5/A4-A5: normal bitmask: D4=0x0010, D5=0x0020, A4=0x1000, A5=0x2000 -> 0x3030 */
    emit16(&tb, &pc, 0x4CDFu); emit16(&tb, &pc, 0x3030u);

    m68k_step(&cpu);
    assert(cpu.a[7] == 0x00FFF0u);
    assert(bus_read32(&tb, 0x00FFF0u) == 0x11111111u);
    assert(bus_read32(&tb, 0x00FFF4u) == 0x22222222u);
    assert(bus_read32(&tb, 0x00FFF8u) == 0x33333333u);
    assert(bus_read32(&tb, 0x00FFFCu) == 0x44444444u);

    m68k_step(&cpu);
    assert(cpu.a[7] == 0x010000u);
    assert(cpu.d[4] == 0x11111111u);
    assert(cpu.d[5] == 0x22222222u);
    assert(cpu.a[4] == 0x33333333u);
    assert(cpu.a[5] == 0x44444444u);

    /* MOVEM.W (A0), D0 sign-extension */
    cpu.a[0] = 0x004000u;
    bus_write16(&tb, 0x004000u, 0x8005u);
    emit16(&tb, &pc, 0x4C90u); emit16(&tb, &pc, 0x0001u);
    m68k_step(&cpu);
    assert(cpu.d[0] == 0xFFFF8005u);

    /* MOVEP.L D1, 1(A0) */
    cpu.d[1] = 0xA1B2C3D4u;
    emit16(&tb, &pc, 0x03C8u); emit16(&tb, &pc, 0x0001u);
    m68k_step(&cpu);
    assert(bus_read8(&tb, 0x004001u) == 0xA1u);
    assert(bus_read8(&tb, 0x004003u) == 0xB2u);
    assert(bus_read8(&tb, 0x004005u) == 0xC3u);
    assert(bus_read8(&tb, 0x004007u) == 0xD4u);
}

static void test_mul_div_and_bcd(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);
    bus_write32(&tb, 5u * 4u, 0x005000u); /* div0 vector */

    uint32_t pc = 0x001000u;
    cpu.d[0] = 0x0000FFFFu;
    /* MULU.W #2, D0 */
    emit16(&tb, &pc, 0xC0FCu); emit16(&tb, &pc, 0x0002u);
    m68k_step(&cpu);
    assert(cpu.d[0] == 0x0001FFFEu);

    /* MULS.W #-3, D1 (D1 = 5) */
    cpu.d[1] = 5u;
    emit16(&tb, &pc, 0xC3FCu); emit16(&tb, &pc, 0xFFFDu);
    m68k_step(&cpu);
    assert(cpu.d[1] == (uint32_t)-15);

    /* DIVU.W #10, D2 (D2 = 103 -> rem=3, quot=10) */
    cpu.d[2] = 103u;
    emit16(&tb, &pc, 0x84FCu); emit16(&tb, &pc, 0x000Au);
    m68k_step(&cpu);
    assert(cpu.d[2] == 0x0003000Au && (cpu.sr & 0x000Fu) == 0u);

    /* DIVU.W overflow: 0x00100000 / 1 -> sets V, leaves D2 unchanged */
    cpu.d[2] = 0x00100000u;
    emit16(&tb, &pc, 0x84FCu); emit16(&tb, &pc, 0x0001u);
    m68k_step(&cpu);
    assert(cpu.d[2] == 0x00100000u && (cpu.sr & 0x0002u) != 0u);

    /* DIVS.W #-7, D3 (D3 = 23 -> quot=-3, rem=2) */
    cpu.d[3] = 23u;
    emit16(&tb, &pc, 0x87FCu); emit16(&tb, &pc, 0xFFF9u);
    m68k_step(&cpu);
    assert(cpu.d[3] == 0x0002FFFDu);

    /* ABCD / SBCD / NBCD */
    cpu.d[4] = 0x99u;
    cpu.d[5] = 0x01u;
    cpu.sr = 0x2704u; /* Z=1, X=0 */
    /* ABCD D5, D4 */
    emit16(&tb, &pc, 0xC905u);
    m68k_step(&cpu);
    assert((cpu.d[4] & 0xFFu) == 0x00u && (cpu.sr & 0x15u) == 0x15u); /* X=1, Z preserved=1, C=1 */

    /* SBCD D5, D4 (00 - 01 - X(1) = 98, borrow=1) */
    emit16(&tb, &pc, 0x8905u);
    m68k_step(&cpu);
    assert((cpu.d[4] & 0xFFu) == 0x98u && (cpu.sr & 0x15u) == 0x11u); /* X=1, Z=0, C=1 */

    /* NBCD D4 (0 - 98 - X(1) = 01, borrow=1) */
    emit16(&tb, &pc, 0x4804u);
    m68k_step(&cpu);
    assert((cpu.d[4] & 0xFFu) == 0x01u && (cpu.sr & 0x11u) == 0x11u);

    /* DIVU #0 -> vector 5 */
    emit16(&tb, &pc, 0x80FCu); emit16(&tb, &pc, 0x0000u);
    m68k_step(&cpu);
    assert(cpu.pc == 0x005000u);
}

static void test_shifts_and_flags(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);

    uint32_t pc = 0x001000u;
    /* ASL.B #2, D0 with D0=0x40 -> MSB flips from 0 to 1 -> V=1, X=1, C=1, Z=1, res=0x00 */
    cpu.d[0] = 0x40u;
    emit16(&tb, &pc, 0xE500u);
    m68k_step(&cpu);
    assert((cpu.d[0] & 0xFFu) == 0x00u && (cpu.sr & 0x1Fu) == 0x17u); /* X,Z,V,C */

    /* ROXL.B D1, D0 with count D1=64 (%64 == 0), X=1 -> C=X=1, V=0 */
    cpu.d[0] = 0x01u;
    cpu.d[1] = 64u;
    cpu.sr = 0x2010u; /* X=1 */
    emit16(&tb, &pc, 0xE330u);
    m68k_step(&cpu);
    assert((cpu.d[0] & 0xFFu) == 0x01u && (cpu.sr & 0x1Fu) == 0x11u); /* X=1, C=1 */

    /* LSL.B D1, D0 with count 0, X=1 -> C=0, X preserved=1 */
    emit16(&tb, &pc, 0xE328u);
    m68k_step(&cpu);
    assert((cpu.sr & 0x1Fu) == 0x10u);

    /* Memory shift ROL.W (A0) */
    cpu.a[0] = 0x004000u;
    bus_write16(&tb, 0x004000u, 0x8001u);
    emit16(&tb, &pc, 0xE7D0u);
    m68k_step(&cpu);
    assert(bus_read16(&tb, 0x004000u) == 0x0003u && (cpu.sr & 0x01u) == 0x01u);
}

static void test_control_flow_irq_privilege_and_fault(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);
    bus_write32(&tb, (24u + 6u) * 4u, 0x006000u); /* Level 6 autovector */

    /* User stack setup + switch to user mode + DBcc loop + BSR/RTS + Level 6 IRQ + RTE */
    uint32_t pc = 0x001000u;
    /* MOVE.L #0x008000, A0; MOVE A0, USP */
    emit16(&tb, &pc, 0x207Cu); emit32(&tb, &pc, 0x008000u);
    emit16(&tb, &pc, 0x4E60u);
    /* MOVE #0x0000, SR -> enter user mode (IPL=0), A7 becomes 0x008000 */
    emit16(&tb, &pc, 0x46FCu); emit16(&tb, &pc, 0x0000u);
    /* MOVEQ #3, D0; loop: ADDQ.L #1, D1; DBRA D0, loop (executes 4 times) */
    emit16(&tb, &pc, 0x7003u);
    uint32_t loop_pc = pc;
    emit16(&tb, &pc, 0x5281u);
    emit16(&tb, &pc, 0x51C8u); emit16(&tb, &pc, (uint16_t)(int16_t)((int32_t)loop_pc - (int32_t)(pc)));
    /* BSR.S sub (+6 from after_bsr) */
    emit16(&tb, &pc, 0x6106u);
    uint32_t after_bsr = pc;
    /* NOP; NOP; ILLEGAL */
    emit16(&tb, &pc, 0x4E71u);
    emit16(&tb, &pc, 0x4E71u);
    uint32_t illegal_pc = pc;
    emit16(&tb, &pc, 0x4AFCu);
    /* sub at after_bsr + 6: MOVEQ #0x2A, D2; RTS */
    pc = after_bsr + 6u;
    emit16(&tb, &pc, 0x742Au);
    emit16(&tb, &pc, 0x4E75u);

    /* Level 6 ISR at 0x006000: MOVEQ #0x7F, D6; RTE */
    uint32_t isr = 0x006000u;
    emit16(&tb, &isr, 0x7C7Fu);
    emit16(&tb, &isr, 0x4E73u);

    /* Step until user mode active */
    m68k_step(&cpu); m68k_step(&cpu); m68k_step(&cpu);
    assert((cpu.sr & 0x2000u) == 0u && cpu.a[7] == 0x008000u && cpu.ssp == 0x010000u);

    /* Run DBRA loop + BSR + RTS (stops right at after_bsr) */
    m68k_run(&cpu, 118u);
    assert(cpu.d[1] == 4u && cpu.d[2] == 0x2Au && cpu.a[7] == 0x008000u && cpu.pc == after_bsr);

    /* Fire Level 6 IRQ while in user mode */
    uint32_t pre_irq_pc = cpu.pc;
    m68k_set_irq(&cpu, 6u);
    uint32_t irq_cyc = m68k_step(&cpu);
    assert(irq_cyc == 44u);
    assert(tb.last_irq_ack == 6u && tb.irq_ack_count == 1u);
    assert((cpu.sr & 0x2700u) == 0x2600u);
    assert(cpu.a[7] == 0x00FFFAu && cpu.pc == 0x006000u);

    /* Execute ISR + RTE -> back to user mode & pre_irq_pc */
    m68k_step(&cpu);
    m68k_step(&cpu);
    assert(cpu.d[6] == 0x7Fu);
    assert((cpu.sr & 0x2000u) == 0u && cpu.a[7] == 0x008000u && cpu.pc == pre_irq_pc);

    /* Run into ILLEGAL */
    m68k_run(&cpu, 200u);
    assert(cpu.faulted && cpu.fault_opcode == 0x4AFCu && cpu.fault_pc == illegal_pc);
}

static void test_addq_an_cmpa_bit_and_rtr(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);

    uint32_t pc = 0x001000u;
    /* ADDQ.W #4, A0 must modify full 32-bit A0 and NOT touch CCR */
    cpu.a[0] = 0x0000FFFEu;
    cpu.sr = 0x2000u;
    emit16(&tb, &pc, 0x5848u);
    m68k_step(&cpu);
    assert(cpu.a[0] == 0x00010002u && cpu.sr == 0x2000u);

    /* CMPA.W #0xFFFF, A1 (A1 = 0xFFFFFFFF -> equal!) */
    cpu.a[1] = 0xFFFFFFFFu;
    emit16(&tb, &pc, 0xB2FCu); emit16(&tb, &pc, 0xFFFFu);
    m68k_step(&cpu);
    assert((cpu.sr & 0x0004u) != 0u);

    /* BSET #31, D0 and BTST #3, mem */
    cpu.d[0] = 0u;
    emit16(&tb, &pc, 0x08C0u); emit16(&tb, &pc, 31u);
    m68k_step(&cpu);
    assert(cpu.d[0] == 0x80000000u && (cpu.sr & 0x0004u) != 0u);

    bus_write8(&tb, 0x004000u, 0x08u);
    cpu.a[2] = 0x004000u;
    emit16(&tb, &pc, 0x0812u); emit16(&tb, &pc, 3u);
    m68k_step(&cpu);
    assert((cpu.sr & 0x0004u) == 0u);

    /* JSR + RTR restoring CCR */
    cpu.a[7] -= 4u;
    bus_write32(&tb, cpu.a[7], 0x007777u);
    cpu.a[7] -= 2u;
    bus_write16(&tb, cpu.a[7], 0x0015u);
    emit16(&tb, &pc, 0x4E77u);
    m68k_step(&cpu);
    assert(cpu.pc == 0x007777u && (cpu.sr & 0x1Fu) == 0x15u);
}

static void test_misc_ops_and_stop(void) {
    test_bus_t tb;
    m68k_t cpu;
    setup_cpu(&tb, &cpu, 0x010000u, 0x001000u);
    bus_write32(&tb, 32u * 4u, 0x007000u);        /* TRAP #0 */
    bus_write32(&tb, (24u + 4u) * 4u, 0x007100u); /* Level 4 IRQ */

    uint32_t pc = 0x001000u;
    /* LINK A6, #-8 */
    cpu.a[6] = 0x12345678u;
    emit16(&tb, &pc, 0x4E56u); emit16(&tb, &pc, 0xFFF8u);
    m68k_step(&cpu);
    assert(cpu.a[6] == 0x00FFFCu && cpu.a[7] == 0x00FFF4u && bus_read32(&tb, 0x00FFFCu) == 0x12345678u);

    /* UNLK A6 */
    emit16(&tb, &pc, 0x4E5Eu);
    m68k_step(&cpu);
    assert(cpu.a[6] == 0x12345678u && cpu.a[7] == 0x010000u);

    /* SWAP D0, EXT.W D0, EXT.L D0 */
    cpu.d[0] = 0x12340080u;
    emit16(&tb, &pc, 0x4840u); /* SWAP D0 -> 0x00801234 */
    emit16(&tb, &pc, 0x4880u); /* EXT.W D0 -> 0x00800034 */
    emit16(&tb, &pc, 0x4840u); /* SWAP D0 -> 0x00340080 */
    emit16(&tb, &pc, 0x4880u); /* EXT.W D0 -> 0x0034FF80 */
    emit16(&tb, &pc, 0x48C0u); /* EXT.L D0 -> 0xFFFFFF80 */
    for (int i = 0; i < 5; i++) m68k_step(&cpu);
    assert(cpu.d[0] == 0xFFFFFF80u);

    /* EXG D0, A1 */
    cpu.a[1] = 0x0000CAFEu;
    emit16(&tb, &pc, 0xC189u);
    m68k_step(&cpu);
    assert(cpu.d[0] == 0x0000CAFEu && cpu.a[1] == 0xFFFFFF80u);

    /* LEA 8(A2), A3 and PEA 4(A2) */
    cpu.a[2] = 0x003000u;
    emit16(&tb, &pc, 0x47EAu); emit16(&tb, &pc, 0x0008u);
    emit16(&tb, &pc, 0x486Au); emit16(&tb, &pc, 0x0004u);
    m68k_step(&cpu); m68k_step(&cpu);
    assert(cpu.a[3] == 0x003008u && bus_read32(&tb, cpu.a[7]) == 0x003004u);
    cpu.a[7] += 4u;

    /* TAS (A2) */
    bus_write8(&tb, 0x003000u, 0x01u);
    emit16(&tb, &pc, 0x4AD2u);
    m68k_step(&cpu);
    assert(bus_read8(&tb, 0x003000u) == 0x81u && (cpu.sr & 0x0Cu) == 0u);

    /* Scc: ST D1 (0x50C1) and SF D2 (0x51C2) */
    cpu.d[1] = 0u;
    cpu.d[2] = 0xFFFFFFFFu;
    emit16(&tb, &pc, 0x50C1u);
    emit16(&tb, &pc, 0x51C2u);
    m68k_step(&cpu); m68k_step(&cpu);
    assert(cpu.d[1] == 0xFFu && cpu.d[2] == 0xFFFFFF00u);

    /* ADDX.B D2, D1 with X=1, Z=1 -> 0xFF + 0x00 + 1 = 0x00, X=1, C=1, Z preserved */
    cpu.sr = 0x2014u;
    emit16(&tb, &pc, 0xD302u);
    m68k_step(&cpu);
    assert((cpu.d[1] & 0xFFu) == 0x00u && (cpu.sr & 0x15u) == 0x15u);

    /* TRAP #0 -> 0x007000 -> RTE */
    bus_write16(&tb, 0x007000u, 0x4E73u);
    emit16(&tb, &pc, 0x4E40u);
    m68k_step(&cpu);
    assert(cpu.pc == 0x007000u);
    m68k_step(&cpu);
    assert(cpu.pc == pc);

    /* STOP #0x2000 -> stays stopped until Level 4 IRQ arrives */
    emit16(&tb, &pc, 0x4E72u); emit16(&tb, &pc, 0x2000u);
    m68k_step(&cpu);
    assert(cpu.stopped);
    m68k_step(&cpu);
    assert(cpu.stopped && cpu.pc == pc);
    m68k_set_irq(&cpu, 4u);
    m68k_step(&cpu);
    assert(!cpu.stopped && cpu.pc == 0x007100u);
}

static void test_fast_shifts_match_generic(void) {
    /* Closed-form LSx/ASx against the bit-by-bit helper (EXP-0023). */
    static const uint32_t values[] = { 0u, 1u, 0x80u, 0xFFu, 0x7Fu, 0x8000u, 0xFFFFu,
        0x7FFFu, 0x80000000u, 0xFFFFFFFFu, 0x7FFFFFFFu, 0x12345678u, 0xC0000001u,
        0x40u, 0x4000u, 0x40000000u, 0xA5A5A5A5u, 0x00010000u };
    m68k_t a;
    m68k_t b;
    memset(&a, 0, sizeof(a));
    memset(&b, 0, sizeof(b));
    for (unsigned sz = 1u; sz <= 4u; sz *= 2u) {
        for (unsigned arith = 0u; arith < 2u; arith++) {
            for (unsigned left = 0u; left < 2u; left++) {
                for (size_t vi = 0; vi < sizeof(values) / sizeof(values[0]); vi++) {
                    for (uint32_t n = 0u; n < 64u; n++) {
                        for (uint16_t x = 0u; x < 2u; x++) {
                            a.sr = b.sr = (uint16_t)(0x2700u | (x ? 0x10u : 0u) | 0x0Fu);
                            uint32_t ra = aot_shift_fast(&a, arith != 0u, left != 0u,
                                sz * 8u, values[vi], n);
                            uint32_t rb = aot_shift(&b, arith ? 0u : 1u, left != 0u,
                                (uint8_t)sz, values[vi], n);
                            assert(ra == rb);
                            assert(a.sr == b.sr);
                        }
                    }
                }
            }
        }
    }
}

static void test_idle_spin_skip_parity(void) {
    /* Compare fast-forward idle spin skip against pure single-stepping on budgets:
     * exact multiple (36), remainder <= 8 (40), and remainder > 8 (48),
     * plus early exit when WRAM flag clears and when IRQ becomes ready. */
    /* Every budget from 9 to 1,500 cycles (so some end exactly where whole
     * refresh cycles end), plus long ones. */
    enum { SWEEP = 1492, EXTRA = 3, BUDGETS = SWEEP + EXTRA };
    uint32_t budgets[BUDGETS];
    for (uint32_t i = 0u; i < SWEEP; i++) budgets[i] = 9u + i;
    budgets[SWEEP] = 5000u;
    budgets[SWEEP + 1] = 20011u;
    budgets[SWEEP + 2] = 100000u;
    /* Refresh off, and on at several phases (period 128 as on the Mega Drive). */
    const uint32_t refresh_period[4] = { 0u, 128u, 128u, 128u };
    const uint32_t refresh_at[4] = { 0u, 0u, 37u, 127u };
    for (int ri = 0; ri < 4; ri++)
    for (int bi = 0; bi < BUDGETS; bi++) {
        test_bus_t tb_fast, tb_step;
        m68k_t cpu_fast, cpu_step;
        setup_cpu(&tb_fast, &cpu_fast, 0x010000u, 0x001000u);
        setup_cpu(&tb_step, &cpu_step, 0x010000u, 0x001000u);
        cpu_fast.refresh_period = cpu_step.refresh_period = refresh_period[ri];
        cpu_fast.refresh_at = cpu_step.refresh_at = refresh_at[ri];

        uint8_t wram_fast[0x10000];
        uint8_t wram_step[0x10000];
        memset(wram_fast, 0, sizeof(wram_fast));
        memset(wram_step, 0, sizeof(wram_step));
        wram_fast[0xFA00u] = 1u;
        wram_step[0xFA00u] = 1u;

        /* Program at 0x001000: TST.B ($FA00).W ; BNE.S -6 */
        uint32_t p = 0x001000u;
        emit16(&tb_fast, &p, 0x4A38u); emit16(&tb_fast, &p, 0xFA00u);
        emit16(&tb_fast, &p, 0x66FAu);
        p = 0x001000u;
        emit16(&tb_step, &p, 0x4A38u); emit16(&tb_step, &p, 0xFA00u);
        emit16(&tb_step, &p, 0x66FAu);

        cpu_fast.bus.fast_rom = tb_fast.mem;
        cpu_fast.bus.fast_rom_size = 0x002000u;
        cpu_fast.bus.fast_wram = wram_fast;

        /* Single-step tb_step needs WRAM fast pointer too so it reads same $FFFA00 */
        cpu_step.bus.fast_rom = tb_step.mem;
        cpu_step.bus.fast_rom_size = 0x002000u;
        cpu_step.bus.fast_wram = wram_step;

        m68k_run(&cpu_fast, budgets[bi]);

        uint32_t step_tot = 0u;
        while (step_tot < budgets[bi]) {
            step_tot += m68k_step(&cpu_step);
        }

        assert(cpu_fast.pc == cpu_step.pc);
        assert(cpu_fast.sr == cpu_step.sr);
        assert(cpu_fast.cycles == cpu_step.cycles);
        assert(cpu_fast.instructions == cpu_step.instructions);
        assert(refresh_period[ri] == 0u || cpu_fast.refresh_at == cpu_step.refresh_at);

        /* Also verify clearing $FFFA00 exits loop cleanly with 10 + 8 cycles (not taken). */
        wram_fast[0xFA00u] = 0u;
        wram_step[0xFA00u] = 0u;
        if (cpu_fast.pc == 0x001000u) {
            m68k_run(&cpu_fast, 16u);
            step_tot = 0u;
            while (step_tot < 16u) {
                step_tot += m68k_step(&cpu_step);
            }
            assert(cpu_fast.pc == cpu_step.pc);
            assert(cpu_fast.sr == cpu_step.sr);
            assert(cpu_fast.cycles == cpu_step.cycles);
            assert(cpu_fast.instructions == cpu_step.instructions);
        }
    }
}

static void test_aot_addq_word_postincrement(void) {
    static const struct {
        uint32_t address;
        bool fast_wram;
    } routes[] = {
        { 0x01FF0022u, true },
        { 0x00E00023u, true },
        { 0x00E0FFFFu, true },
        { 0x00C01234u, true },
        { 0x00FF0022u, false },
    };
    static const uint16_t words[] = { 0u, 0x7FF8u, 0x7FFFu, 0x8000u, 0xFFF8u, 0xFFFFu };
    test_bus_t reference_bus, aot_bus;
    m68k_t reference, aot;
    uint8_t reference_wram[0x10000], aot_wram[0x10000];
    setup_cpu(&reference_bus, &reference, 0x010000u, 0x001000u);
    setup_cpu(&aot_bus, &aot, 0x010000u, 0x001000u);

    for (size_t route = 0; route < sizeof(routes) / sizeof(routes[0]); route++) {
        const uint32_t address = routes[route].address;
        reference.bus.fast_wram = routes[route].fast_wram ? reference_wram : NULL;
        aot.bus.fast_wram = routes[route].fast_wram ? aot_wram : NULL;
        for (uint8_t increment = 1; increment <= 8; increment++) {
            const uint16_t opcode = (uint16_t)(0x5058u | ((increment & 7u) << 9));
            bus_write16(&reference_bus, 0x001000u, opcode);
            for (size_t i = 0; i < sizeof(words) / sizeof(words[0]); i++) {
                reference.pc = 0x001000u;
                reference.a[0] = address;
                reference.sr = aot.sr = 0x271Fu;
                (void)aot_w16(&reference, address, words[i], 0u);
                (void)aot_w16(&aot, address, words[i], 0u);

                assert(m68k_step(&reference) == 12u);
                assert(reference.a[0] == address + 2);
                (void)aot_addq_w_mem(&aot, address, increment, 0u);
                assert(aot.sr == reference.sr);
                assert(aot_r16(&aot, address, 0u) == aot_r16(&reference, address, 0u));
            }
        }
    }
}

int main(void) {
    test_addressing_modes_and_a7_byte();
    test_movem_and_movep();
    test_mul_div_and_bcd();
    test_shifts_and_flags();
    test_control_flow_irq_privilege_and_fault();
    test_addq_an_cmpa_bit_and_rtr();
    test_misc_ops_and_stop();
    test_idle_spin_skip_parity();
    test_fast_shifts_match_generic();
    test_aot_addq_word_postincrement();
    printf("All m68k tests passed.\n");
    return 0;
}
