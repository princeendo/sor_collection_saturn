/*
 * Native routine hooks (EXP-0043): the interpreter's BSR/JSR dispatch to
 * m68k_set_natives tables, its timing, and the tools/host_ref/sor2_lifted_seed memory accessors.
 * Synthetic ROM and work RAM only.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Check every memory primitive's alignment as a strict target would. */
#define NAT_CHECK_ALIGN
#define NAT_ALIGN_FAIL_HOOK
#include "../../tools/host_ref/sor2_lifted_seed/native.h"

static unsigned g_align_fails;
static unsigned g_align_width;
void nat_align_fail(const void *p, unsigned width) {
    (void)p;
    g_align_fails++;
    g_align_width = width;
}

enum { ROM_SIZE = 0x1000u, ENTRY = 0x100u, ROUTINE = 0x200u, OTHER = 0x300u, STACK = 0xFFFF00u };

/* 4-byte aligned, as the Saturn's buffers are: host pointer parity = address parity. */
static _Alignas(4) uint8_t g_rom[ROM_SIZE];
static _Alignas(4) uint8_t g_wram[0x10000];
static uint32_t g_dev_addr;
static uint32_t g_dev_value;
static unsigned g_dev_writes;
static unsigned g_dev_reads;
static unsigned g_calls;

static uint8_t dev_read8(void *ctx, uint32_t addr) {
    (void)ctx;
    g_dev_reads++;
    g_dev_addr = addr;
    return 0x5Au;
}
static uint16_t dev_read16(void *ctx, uint32_t addr) {
    (void)ctx;
    g_dev_reads++;
    g_dev_addr = addr;
    return 0x1357u;
}
static uint32_t dev_read32(void *ctx, uint32_t addr) {
    (void)ctx;
    g_dev_reads++;
    g_dev_addr = addr;
    return 0x2468ACE0u;
}
static void dev_write8(void *ctx, uint32_t addr, uint8_t v) {
    (void)ctx;
    g_dev_writes++;
    g_dev_addr = addr;
    g_dev_value = v;
}
static void dev_write16(void *ctx, uint32_t addr, uint16_t v) {
    (void)ctx;
    g_dev_writes++;
    g_dev_addr = addr;
    g_dev_value = v;
}
static void dev_write32(void *ctx, uint32_t addr, uint32_t v) {
    (void)ctx;
    g_dev_writes++;
    g_dev_addr = addr;
    g_dev_value = v;
}

static void put16(uint8_t *p, uint16_t v) {
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

/* A routine that sets D0.W and returns a 40-cycle body. */
static uint32_t native_set_d0(m68k_t *cpu) {
    g_calls++;
    cpu->d[0] = (cpu->d[0] & 0xFFFF0000u) | 0x1234u;
    return 40u;
}
static uint32_t native_long(m68k_t *cpu) {
    (void)cpu;
    g_calls++;
    return 300u;
}
static uint32_t native_other(m68k_t *cpu) {
    (void)cpu;
    return 1u;
}

static const m68k_native_entry_t k_table[] = {
    { 0x080u, native_other },
    { ROUTINE, native_set_d0 },
    { 0x280u, native_other },
};
static const m68k_native_entry_t k_long[] = { { ROUTINE, native_long } };

/* CPU at ENTRY in supervisor mode, A7 = STACK, no refresh. */
static void setup(m68k_t *cpu, const uint16_t *code, size_t words) {
    memset(g_rom, 0, sizeof(g_rom));
    memset(g_wram, 0, sizeof(g_wram));
    for (size_t i = 0; i < words; i++) {
        put16(g_rom + ENTRY + 2u * i, code[i]);
    }
    put16(g_rom + ROUTINE, 0x4E75u); /* RTS, for the interpreted path */
    m68k_bus_t bus = { 0 };
    bus.read8 = dev_read8;
    bus.read16 = dev_read16;
    bus.read32 = dev_read32;
    bus.write8 = dev_write8;
    bus.write16 = dev_write16;
    bus.write32 = dev_write32;
    bus.fast_rom = g_rom;
    bus.fast_rom_size = ROM_SIZE;
    bus.fast_wram = g_wram;
    m68k_init(cpu, &bus);
    cpu->sr = 0x2700u;
    cpu->a[7] = STACK;
    cpu->ssp = STACK;
    cpu->pc = ENTRY;
    cpu->irq_on_run_only = true;
    g_calls = 0u;
    g_dev_reads = 0u;
    g_dev_writes = 0u;
}

static void test_lookup(void) {
    m68k_t cpu;
    setup(&cpu, NULL, 0u);
    assert(m68k_native_at(&cpu, ROUTINE) == NULL);
    m68k_set_natives(&cpu, k_table, 3u);
    assert(m68k_native_at(&cpu, 0x080u) == native_other);
    assert(m68k_native_at(&cpu, ROUTINE) == native_set_d0);
    assert(m68k_native_at(&cpu, 0xFF000000u | ROUTINE) == native_set_d0); /* 24-bit */
    assert(m68k_native_at(&cpu, 0x280u) == native_other);
    assert(m68k_native_at(&cpu, 0x282u) == NULL);
    assert(m68k_native_at(&cpu, 0x000u) == NULL);
    m68k_set_natives(&cpu, k_table, 0u);
    assert(cpu.natives == NULL && m68k_native_at(&cpu, ROUTINE) == NULL);
}

static void test_bsr_calls_native(void) {
    /* BSR.W ROUTINE; NOP */
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u), 0x4E71u };
    m68k_t cpu;
    setup(&cpu, code, 3u);
    m68k_set_natives(&cpu, k_table, 3u);
    cpu.d[0] = 0xABCD0000u;
    const uint32_t cyc = m68k_step(&cpu);
    assert(g_calls == 1u && cpu.native_calls_total == 1u);
    assert(cpu.pc == ENTRY + 4u);           /* continues after the call */
    assert(cpu.a[7] == STACK);              /* nothing pushed */
    assert(g_wram[0xFEFC] == 0u && g_wram[0xFEFF] == 0u);
    assert(cpu.d[0] == 0xABCD1234u);
    assert(cyc == 18u + 40u + 16u && cpu.cycles == 74u);
    assert(cpu.instructions == 1u);
    (void)m68k_step(&cpu);                  /* the NOP after it */
    assert(cpu.pc == ENTRY + 6u);
}

static void test_bsr_short_and_jsr(void) {
    /* BSR.S ROUTINE from ROUTINE - $40: displacement $3E. */
    m68k_t cpu;
    setup(&cpu, NULL, 0u);
    m68k_set_natives(&cpu, k_table, 3u);
    put16(g_rom + ROUTINE - 0x40u, 0x613Eu);
    cpu.pc = ROUTINE - 0x40u;
    assert(m68k_step(&cpu) == 18u + 40u + 16u);
    assert(cpu.pc == ROUTINE - 0x3Eu && cpu.a[7] == STACK && g_calls == 1u);

    /* JSR ROUTINE (absolute long): 20 cycles */
    static const uint16_t jsr[] = { 0x4EB9u, 0x0000u, ROUTINE };
    setup(&cpu, jsr, 3u);
    m68k_set_natives(&cpu, k_table, 3u);
    assert(m68k_step(&cpu) == 20u + 40u + 16u);
    assert(cpu.pc == ENTRY + 6u && cpu.a[7] == STACK && g_calls == 1u);

    /* JSR (A0): 16 cycles */
    static const uint16_t jsr_a0[] = { 0x4E90u };
    setup(&cpu, jsr_a0, 1u);
    m68k_set_natives(&cpu, k_table, 3u);
    cpu.a[0] = ROUTINE;
    assert(m68k_step(&cpu) == 16u + 40u + 16u);
    assert(cpu.pc == ENTRY + 2u && g_calls == 1u);
}

static void test_without_table_or_entry(void) {
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u) };
    m68k_t cpu;
    /* No table: an ordinary BSR. */
    setup(&cpu, code, 2u);
    assert(m68k_step(&cpu) == 18u);
    assert(cpu.pc == ROUTINE && cpu.a[7] == STACK - 4u);
    assert(g_wram[0xFEFE] == 0x01u && g_wram[0xFEFF] == 0x04u); /* return address $104 */
    (void)m68k_step(&cpu); /* RTS */
    assert(cpu.pc == ENTRY + 4u && cpu.cycles == 34u);
    /* A table without the target: an ordinary BSR. */
    setup(&cpu, code, 2u);
    m68k_set_natives(&cpu, k_long, 0u);
    m68k_set_natives(&cpu, &k_table[2], 1u);
    assert(m68k_step(&cpu) == 18u && cpu.pc == ROUTINE && g_calls == 0u);
    /* JMP to a hooked entry runs it on the interpreter. */
    static const uint16_t jmp[] = { 0x4EF9u, 0x0000u, ROUTINE };
    setup(&cpu, jmp, 3u);
    m68k_set_natives(&cpu, k_table, 3u);
    (void)m68k_step(&cpu);
    assert(cpu.pc == ROUTINE && g_calls == 0u);
    /* m68k_reset keeps the table. */
    put16(g_rom + 4u, ENTRY);
    m68k_reset(&cpu);
    assert(cpu.natives == k_table && cpu.native_count == 3u);
}

static void test_refresh_inside_the_routine(void) {
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u) };
    m68k_t cpu;
    setup(&cpu, code, 2u);
    m68k_set_natives(&cpu, k_long, 1u);
    cpu.refresh_period = 128u;
    cpu.refresh_at = 128u;
    /* 18 + 300 + 16 = 334 cycles; refreshes due at 128 and 256 add 2 each. */
    assert(m68k_step(&cpu) == 334u);
    assert(cpu.cycles == 338u && cpu.delay_cycles_total == 4u);
    assert(cpu.refresh_at == 384u);
}

static void test_accessors(void) {
    m68k_t cpu;
    setup(&cpu, NULL, 0u);
    put16(g_wram + 0x1234u, 0xBEEFu);
    put16(g_rom + 0x400u, 0x0123u);
    put16(g_rom + 0x402u, 0x4567u);
    assert(nat_r16(&cpu, 0xFF1234u) == 0xBEEFu);
    assert(nat_r16(&cpu, 0xFFFF1234u) == 0xBEEFu);     /* 24-bit addresses */
    assert(nat_r16(&cpu, 0xE01234u) == 0xBEEFu);       /* mirror */
    assert(nat_r8(&cpu, 0xFF1235u) == 0xEFu);
    assert(nat_r32(&cpu, 0x400u) == 0x01234567u);
    assert(g_dev_reads == 0u);
    assert(nat_r16(&cpu, 0xC00004u) == 0x1357u && g_dev_reads == 1u && g_dev_addr == 0xC00004u);
    assert(nat_r8(&cpu, 0xA10001u) == 0x5Au && g_dev_reads == 2u);
    assert(nat_r32(&cpu, 0x2000u) == 0x2468ACE0u && g_dev_reads == 3u); /* past the ROM */
    nat_w32(&cpu, 0xFF2000u, 0x11223344u);
    assert(g_wram[0x2000] == 0x11u && g_wram[0x2003] == 0x44u);
    nat_w16(&cpu, 0xFF2000u, 0xA1B2u);
    assert(nat_r32(&cpu, 0xFF2000u) == 0xA1B23344u);
    nat_w8(&cpu, 0xFF2003u, 0x99u);
    assert(nat_r16(&cpu, 0xFF2002u) == 0x3399u);
    /* A long at the last word of work RAM wraps to the first (review of EXP-0043). */
    nat_ram_w32(g_wram, 0xFFFFFEu, 0xCAFE5678u);
    assert(g_wram[0xFFFE] == 0xCAu && g_wram[0xFFFF] == 0xFEu);
    assert(g_wram[0x0000] == 0x56u && g_wram[0x0001] == 0x78u);
    assert(nat_ram_r32(g_wram, 0xFFFFFEu) == 0xCAFE5678u);
    assert(g_dev_writes == 0u);
    nat_w16(&cpu, 0xC00000u, 0x8F02u);
    assert(g_dev_writes == 1u && g_dev_addr == 0xC00000u && g_dev_value == 0x8F02u);
    nat_w8(&cpu, 0x000100u, 0x12u); /* a ROM write goes to the bus */
    assert(g_dev_writes == 2u && g_rom[0x100] == 0u);
    /* A long at the end of work RAM wraps within it, as in the interpreter. */
    nat_w32(&cpu, 0xFFFFFEu, 0xCAFEF00Du);
    assert(g_wram[0xFFFE] == 0xCAu && g_wram[0xFFFF] == 0xFEu);
    assert(g_wram[0x0000] == 0xF0u && g_wram[0x0001] == 0x0Du);
    assert(nat_r32(&cpu, 0xFFFFFEu) == 0xCAFEF00Du);

    uint8_t *ram = nat_wram(&cpu);
    assert(nat_ram_r16(ram, 0xFFFF1234u) == 0xBEEFu);
    nat_ram_w16(ram, 0xFFFFEC80u, 0x0102u);
    nat_ram_w32(ram, 0xFFEC84u, 0x03040506u);
    nat_ram_w8(ram, 0xEC88u, 0x07u);
    assert(nat_ram_r16(ram, 0xFFEC80u) == 0x0102u && nat_ram_r32(ram, 0xFFEC84u) == 0x03040506u);
    assert(nat_ram_r8(ram, 0xFFEC88u) == 0x07u);
    assert(nat_in_wram(0xFFFFEF00u) && nat_in_wram(0xE00000u) && !nat_in_wram(0xC00000u));

    assert(nat_host(&cpu, 0x400u, 4u) == g_rom + 0x400u);
    assert(nat_host(&cpu, ROM_SIZE - 2u, 2u) == g_rom + ROM_SIZE - 2u);
    assert(nat_host(&cpu, ROM_SIZE - 2u, 3u) == NULL);
    assert(nat_host(&cpu, 0xFFFFF0u, 16u) == g_wram + 0xFFF0u);
    assert(nat_host(&cpu, 0xFFFFF0u, 17u) == NULL);
    assert(nat_host(&cpu, 0xC00000u, 2u) == NULL);

    assert(nat_sx16(0x8000u) == 0xFFFF8000u && nat_sx16(0x7FFFu) == 0x7FFFu);
    cpu.d[3] = 0x12345678u;
    nat_set_dw(&cpu, 3u, 0xABCDu);
    assert(cpu.d[3] == 0x1234ABCDu && nat_dw(&cpu, 3u) == 0xABCDu);

    cpu.pc = 0x1234u;
    assert(nat_fault(&cpu) == 0u && cpu.faulted && cpu.fault_pc == 0x1234u);
}

/*
 * A 68000 long is only word-aligned; a strict big-endian target (the SH-2)
 * faults on a 32-bit access at an address that is 2 mod 4. Longs at such
 * addresses must go through without any access wider than its alignment,
 * and a word at an odd address (which the 68000 would also fault on) is
 * reported.
 */
static void test_alignment(void) {
    m68k_t cpu;
    setup(&cpu, NULL, 0u);
    g_align_fails = 0u;
    put16(g_rom + 0x402u, 0x0123u);
    put16(g_rom + 0x404u, 0x4567u);
    assert(nat_r32(&cpu, 0x402u) == 0x01234567u);                 /* ROM, 2 mod 4 */
    nat_w32(&cpu, 0xFF2002u, 0x89ABCDEFu);                         /* work RAM, 2 mod 4 */
    assert(nat_r32(&cpu, 0xFF2002u) == 0x89ABCDEFu);
    uint8_t *ram = nat_wram(&cpu);
    nat_ram_w32(ram, 0xFFFF2012u, 0x10203040u);                    /* an object's +$12 */
    assert(nat_ram_r32(ram, 0xFF2012u) == 0x10203040u);
    assert(nat_be32(g_rom + 0x402u) == 0x01234567u);
    nat_put32(g_wram + 0x3006u, 0xA5A55A5Au);
    assert(nat_be32(g_wram + 0x3006u) == 0xA5A55A5Au);
    assert(g_align_fails == 0u);
    (void)nat_be16(g_wram + 0x3001u);                               /* odd: reported */
    assert(g_align_fails == 1u && g_align_width == 2u);
    g_align_fails = 0u;
}

/*
 * m68k_call (EXP-0045, task 7): a native routine that runs a 68000
 * subroutine. native_calls_68k sets D1, spends 30 cycles of its own, runs
 * the subroutine at g_callee (nat_call: its own 30 passed to the bus first,
 * the subroutine's time then in the present) and returns 10 more. g_took is
 * how far the present moved during the subroutine.
 */
enum { CALLEE = 0x400u, NESTED = 0x480u, SPIN = 0x500u, BAD = 0x540u, STOPS = 0x580u,
       UNWIND = 0x5C0u };
static uint32_t g_callee;
static uint32_t g_took;
static uint32_t native_calls_68k(m68k_t *cpu) {
    cpu->d[1] = 0x11u;
    uint32_t cycles = 30u;
    const uint64_t before = m68k_now(cpu);
    nat_call(cpu, g_callee, &cycles);
    if (cpu->faulted) return 0u;
    assert(cycles == 0u);
    g_took = (uint32_t)(m68k_now(cpu) - before) - 30u;
    return cycles + 10u;
}
static const m68k_native_entry_t k_call[] = {
    { ROUTINE, native_calls_68k },
    { 0x280u, native_set_d0 },
};

static void setup_call(m68k_t *cpu, uint32_t callee) {
    /* BSR.W ROUTINE; NOP */
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u), 0x4E71u };
    setup(cpu, code, 3u);
    /* CALLEE: MOVE.W #$1234,D2 (8); MOVEQ #7,D3 (4); RTS (16) */
    put16(g_rom + CALLEE, 0x343Cu);
    put16(g_rom + CALLEE + 2u, 0x1234u);
    put16(g_rom + CALLEE + 4u, 0x7607u);
    put16(g_rom + CALLEE + 6u, 0x4E75u);
    /* NESTED: BSR.W $280 (a native routine); RTS */
    put16(g_rom + NESTED, 0x6100u);
    put16(g_rom + NESTED + 2u, (uint16_t)(0x280u - (NESTED + 2u)));
    put16(g_rom + NESTED + 4u, 0x4E75u);
    /* SPIN: BRA.S * */
    put16(g_rom + SPIN, 0x60FEu);
    /* BAD: MOVE.L #sentinel,-(A7); RTS (to the sentinel, A7 4 bytes low) */
    put16(g_rom + BAD, 0x2F3Cu);
    put16(g_rom + BAD + 2u, (uint16_t)(M68K_CALL_SENTINEL >> 16));
    put16(g_rom + BAD + 4u, (uint16_t)M68K_CALL_SENTINEL);
    put16(g_rom + BAD + 6u, 0x4E75u);
    /* STOPS: STOP #$2700 */
    put16(g_rom + STOPS, 0x4E72u);
    put16(g_rom + STOPS + 2u, 0x2700u);
    /* UNWIND: ADDQ.L #4,A7; RTS (drops its return address, returns further up) */
    put16(g_rom + UNWIND, 0x588Fu);
    put16(g_rom + UNWIND + 2u, 0x4E75u);
    m68k_set_natives(cpu, k_call, 2u);
    g_callee = callee;
    g_took = 0u;
}

static void test_call_68k_subroutine(void) {
    m68k_t cpu;
    setup_call(&cpu, CALLEE);
    cpu.d[2] = 0xAAAA0000u;
    const uint32_t cyc = m68k_step(&cpu);
    assert(g_took == 8u + 4u + 16u);
    /* The step's value leaves out time that went into the present inside it. */
    assert(cyc == 18u + 10u + 16u && cpu.cycles == 18u + 30u + 28u + 10u + 16u);
    assert(!cpu.faulted);
    assert(cpu.pc == ENTRY + 4u && cpu.a[7] == STACK); /* after the BSR */
    assert(cpu.d[1] == 0x11u && cpu.d[2] == 0xAAAA1234u && cpu.d[3] == 7u);
    assert((cpu.sr & 0x1Fu) == 0u);                    /* MOVEQ #7: N Z V C clear */
    assert(cpu.instructions == 1u + 3u);
    assert(cpu.native_calls_total == 1u);
    /* the sentinel is left in the dead stack */
    assert(g_wram[0xFEFC] == 0x00u && g_wram[0xFEFD] == 0xFFu);
    assert(g_wram[0xFEFE] == 0xFFu && g_wram[0xFEFF] == 0xFFu);
    (void)m68k_step(&cpu); /* the NOP */
    assert(cpu.pc == ENTRY + 6u);
}

static void test_call_reaches_native(void) {
    m68k_t cpu;
    setup_call(&cpu, NESTED);
    cpu.d[0] = 0xABCD0000u;
    const uint32_t cyc = m68k_step(&cpu);
    /* NESTED: a BSR to the native routine (18 + 40 + 16), then its RTS (16) */
    assert(g_took == 18u + 40u + 16u + 16u);
    assert(cyc == 18u + 10u + 16u && cpu.cycles == 18u + 30u + g_took + 10u + 16u);
    assert(cpu.d[0] == 0xABCD1234u && g_calls == 1u && cpu.native_calls_total == 2u);
    assert(cpu.pc == ENTRY + 4u && cpu.a[7] == STACK && !cpu.faulted);
    assert(cpu.instructions == 1u + 2u);
}

static void test_call_refresh_charged_once(void) {
    m68k_t cpu;
    setup_call(&cpu, CALLEE);
    cpu.refresh_period = 128u;
    cpu.refresh_at = 50u;
    /* 102 cycles; one refresh due at 50, charged by the native call alone */
    (void)m68k_step(&cpu);
    assert(cpu.cycles == 104u && cpu.delay_cycles_total == 2u && cpu.refresh_at == 178u);
    assert(cpu.insn_cycles_total == 102u);
}

/*
 * nat_resume: the routine's own word is on the stack below its return
 * address slot; the 68000 tail at RESUME pops it into D4 and returns.
 * nat_jsr: a JSR through a table reaches the native routine as C.
 */
enum { RESUME = 0x600u };
static uint32_t native_resumes(m68k_t *cpu) {
    const uint32_t sp = cpu->a[7];
    cpu->a[7] = sp - 6u;
    nat_w16(cpu, sp - 6u, 0xBEEFu);
    uint32_t cycles = 0u;
    nat_jsr(cpu, 0x280u, &cycles); /* native_set_d0: 40 + RTS, not yet passed on */
    assert(cycles == 40u + 16u && cpu->native_calls_total == 2u);
    cycles += 10u;
    nat_resume(cpu, RESUME, sp, &cycles); /* its RTS is the hook's to charge */
    return cycles;
}
static void test_resume_and_jsr(void) {
    static const m68k_native_entry_t table[] = {
        { ROUTINE, native_resumes },
        { 0x280u, native_set_d0 },
    };
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u) };
    m68k_t cpu;
    setup(&cpu, code, 2u);
    put16(g_rom + RESUME, 0x381Fu);     /* MOVE.W (A7)+,D4 (8) */
    put16(g_rom + RESUME + 2u, 0x4E75u); /* RTS (16) */
    m68k_set_natives(&cpu, table, 2u);
    cpu.d[0] = 0x55550000u;
    /* 18 + 56 + 10 + (8 + 16 - 16) + 16 */
    (void)m68k_step(&cpu);
    assert(cpu.cycles == 18u + 56u + 10u + 8u + 16u);
    assert(!cpu.faulted && cpu.pc == ENTRY + 4u && cpu.a[7] == STACK);
    assert((cpu.d[4] & 0xFFFFu) == 0xBEEFu && cpu.d[0] == 0x55551234u);
    assert(g_wram[0xFEFC] == 0x00u && g_wram[0xFEFF] == 0xFFu); /* sentinel in the slot */
}

/* nat_spend: bus time moves inside the routine; the hook charges it once. */
static uint32_t g_seen_now;
static uint32_t native_spends(m68k_t *cpu) {
    nat_spend(cpu, 100u);
    g_seen_now = (uint32_t)m68k_now(cpu);
    return 20u;
}
static void test_spend(void) {
    static const m68k_native_entry_t table[] = { { ROUTINE, native_spends } };
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u) };
    m68k_t cpu;
    setup(&cpu, code, 2u);
    m68k_set_natives(&cpu, table, 1u);
    cpu.refresh_period = 128u;
    cpu.refresh_at = 50u;
    /* 18 + 100 + 20 + 16 = 154 cycles from 0; one refresh due at 50, which
     * the spend charges, so the bus sees it (EXP-0063). The step's value
     * leaves out the 100 (already in the present). */
    assert(m68k_step(&cpu) == 54u);
    assert(g_seen_now == 102u);
    assert(cpu.cycles == 156u && cpu.refresh_at == 178u && cpu.insn_cycles_total == 154u);
    assert(cpu.delay_cycles_total == 2u);
}

/*
 * A halt inside a native routine (a DMA or FIFO wait): the refresh deadlines
 * before its end fold into one delay, as at the interpreter's first
 * instruction after it (EXP-0063).
 */
static uint32_t native_halts(m68k_t *cpu) {
    nat_spend(cpu, 20u);              /* 20: before the deadline at 50 */
    m68k_halt_until(cpu, 400u, 0u);   /* past 50, 178 and 306 */
    nat_spend(cpu, 10u);              /* one delay at 400, the next due at 528 */
    g_seen_now = (uint32_t)m68k_now(cpu);
    return 20u;
}
static void test_spend_after_halt(void) {
    static const m68k_native_entry_t table[] = { { ROUTINE, native_halts } };
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u) };
    m68k_t cpu;
    setup(&cpu, code, 2u);
    m68k_set_natives(&cpu, table, 1u);
    cpu.refresh_period = 128u;
    cpu.refresh_at = 50u;
    (void)m68k_step(&cpu);
    assert(g_seen_now == 412u);
    /* 400 + 2 + 10, then the BSR, the routine's 20 and the RTS: 466. */
    assert(cpu.cycles == 466u && cpu.delay_cycles_total == 2u && cpu.refresh_at == 528u);
}

static void test_call_never_returns(void) {
    m68k_t cpu;
    setup_call(&cpu, SPIN);
    (void)m68k_step(&cpu);
    assert(cpu.faulted && cpu.fault_pc == SPIN && cpu.fault_opcode == 0u);
    assert(cpu.instructions == M68K_CALL_MAX_INSNS); /* the BSR itself is not counted */
    assert(m68k_step(&cpu) == 0u);                   /* a faulted CPU stays stopped */

    setup_call(&cpu, BAD); /* returns to the sentinel with A7 elsewhere */
    (void)m68k_step(&cpu);
    assert(cpu.faulted && cpu.fault_pc == M68K_CALL_SENTINEL && cpu.a[7] == STACK - 4u);

    setup_call(&cpu, STOPS); /* waits for an interrupt that cannot come */
    (void)m68k_step(&cpu);
    assert(cpu.faulted && cpu.fault_pc == STOPS + 4u && !cpu.stopped);

    /* Unwinds the native routine's frame: stopped at once (task 7), not after the bound. */
    setup_call(&cpu, UNWIND);
    put16(g_wram + 0xFF00u, 0x0000u);
    put16(g_wram + 0xFF02u, 0x0700u); /* what the RTS pops: $000700 */
    (void)m68k_step(&cpu);
    assert(cpu.faulted && cpu.fault_pc == 0x700u && cpu.a[7] == STACK + 4u);
    assert(cpu.instructions == 2u);
}

/*
 * Task 7: a native routine hands itself back before changing anything.
 * Called by the interpreter's hook, the hook makes the call as the 68000
 * does; called through nat_jsr, it runs as 68000 code from its entry.
 */
static uint32_t native_declines(m68k_t *cpu) {
    return nat_decline(cpu, ROUTINE);
}
static uint32_t native_jsr_to_decliner(m68k_t *cpu) {
    uint32_t cycles = 4u;
    nat_jsr(cpu, ROUTINE, &cycles);
    return cycles;
}
static void test_decline(void) {
    static const m68k_native_entry_t table[] = {
        { ROUTINE, native_declines },
        { 0x280u, native_jsr_to_decliner },
    };
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u), 0x4E71u };
    m68k_t cpu;
    setup(&cpu, code, 3u);
    m68k_set_natives(&cpu, table, 2u);
    assert(m68k_step(&cpu) == 18u); /* the BSR as the 68000 makes it */
    assert(cpu.pc == ROUTINE && cpu.a[7] == STACK - 4u);
    assert(g_wram[0xFEFE] == 0x01u && g_wram[0xFEFF] == 0x04u); /* return address $104 */
    assert(cpu.native_calls_total == 0u && cpu.native_declines_total == 1u);
    assert(cpu.native_decline_pc == 0u && !cpu.native_declined);
    (void)m68k_step(&cpu); /* ROUTINE's RTS, interpreted */
    assert(cpu.pc == ENTRY + 4u && cpu.a[7] == STACK && cpu.cycles == 18u + 16u);

    /* Through nat_jsr: not the hook's call, so ROUTINE runs as 68000 code (its RTS). */
    static const uint16_t code2[] = { 0x6100u, (uint16_t)(0x280u - ENTRY - 2u) };
    setup(&cpu, code2, 2u);
    m68k_set_natives(&cpu, table, 2u);
    (void)m68k_step(&cpu);
    assert(!cpu.faulted && cpu.pc == ENTRY + 4u && cpu.a[7] == STACK);
    assert(cpu.native_declines_total == 0u && cpu.native_calls_total == 2u);
    /* BSR 18 + 4 + RTS 16 (interpreted) + 0 + the hook's RTS 16 */
    assert(cpu.cycles == 18u + 4u + 16u + 16u);
}

/*
 * Task 7, relaxed timing: 68000 code run from a native routine that halts
 * the CPU (a DMA) keeps the relaxed modes' totals consistent, and time
 * only moves forward from one call to the next.
 */
enum { HALTS = 0x640u };
static uint64_t g_seen[4];
static unsigned g_seen_count;
static m68k_t *g_halt_cpu;
static void halt_write16(void *ctx, uint32_t addr, uint16_t v) {
    dev_write16(ctx, addr, v);
    m68k_halt_until(g_halt_cpu, m68k_now(g_halt_cpu) + 100u, 0u);
}
static uint16_t seen_read16(void *ctx, uint32_t addr) {
    if (g_seen_count < 4u) g_seen[g_seen_count++] = m68k_now(g_halt_cpu);
    return dev_read16(ctx, addr);
}
static uint32_t native_calls_twice(m68k_t *cpu) {
    uint32_t cycles = 30u;
    nat_call(cpu, HALTS, &cycles);
    cycles += 20u;
    nat_call(cpu, HALTS, &cycles);
    return cycles + 10u;
}
static void run_relaxed(m68k_timing_t mode) {
    static const m68k_native_entry_t table[] = { { ROUTINE, native_calls_twice } };
    uint16_t code[2 + 120 + 1];
    code[0] = 0x6100u;
    code[1] = (uint16_t)(ROUTINE - ENTRY - 2u);
    for (unsigned i = 2u; i < 2u + 120u; i++) code[i] = 0x4E71u; /* NOPs */
    code[2 + 120] = 0x60FEu;                                       /* BRA.S * */
    m68k_t cpu;
    setup(&cpu, code, 2u + 120u + 1u);
    cpu.bus.write16 = halt_write16;
    cpu.bus.read16 = seen_read16;
    g_halt_cpu = &cpu;
    g_seen_count = 0u;
    /* HALTS: MOVE.W D0,$C00000 (16, halts 100); MOVE.W $C00004,D1 (16); RTS */
    static const uint16_t halts[] = { 0x33C0u, 0x00C0u, 0x0000u, 0x3239u, 0x00C0u, 0x0004u, 0x4E75u };
    for (unsigned i = 0u; i < 7u; i++) put16(g_rom + HALTS + 2u * i, halts[i]);
    m68k_set_natives(&cpu, table, 1u);
    m68k_set_timing(&cpu, mode);
    (void)m68k_step(&cpu); /* the BSR: the native call */
    assert(!cpu.faulted && g_seen_count == 2u);
    /* The first read after the routine's 30, the write and its halt; the
     * second after the first call's read and RTS, 20 more and the same. */
    assert(g_seen[0] == 30u + 16u + 100u);
    assert(g_seen[1] == g_seen[0] + 16u + 16u + 20u + 16u + 100u);
    /* Instruction time 30 + 48 + 20 + 48, the hook's 18 + 10 + 16; the halts not.
     * A relaxed mode settles inside the call (EXP-0049): the delay owed after
     * the second read (130 instruction cycles) is charged there. */
    const uint32_t settled = (mode != M68K_TIMING_EXACT) ? 2u : 0u;
    assert(cpu.insn_cycles_total == 190u && cpu.cycles == 390u + settled &&
           cpu.delay_cycles_total == settled);
    (void)m68k_run(&cpu, 600u);
    assert(!cpu.faulted);
    if (mode != M68K_TIMING_EXACT) {
        /* No translated code: 2 per 128 instruction cycles, halted time excluded. */
        assert(cpu.delay_cycles_total == 2u * (cpu.insn_cycles_total / M68K_BULK_PERIOD));
    }
    assert(cpu.cycles == cpu.insn_cycles_total + cpu.delay_cycles_total + 200u);
}
static void test_call_relaxed_timing(void) {
    run_relaxed(M68K_TIMING_BULK);
    run_relaxed(M68K_TIMING_TRANSFER);
    run_relaxed(M68K_TIMING_EXACT); /* refresh off in this setup: the same totals, no delay */
}

/*
 * EXP-0049: 68000 code run from a native routine on the interpreter sees
 * settled time at its bus accesses in a relaxed mode, as translated code
 * does (it settles before each access): the delay owed for the time run so
 * far, the native routine's own included, is charged between instructions.
 */
enum { LONGC = 0x700u };
static uint32_t native_calls_long(m68k_t *cpu) {
    uint32_t cycles = 30u;
    nat_call(cpu, LONGC, &cycles);
    return cycles + 10u;
}
static void run_relaxed_settles(m68k_timing_t mode) {
    static const m68k_native_entry_t table[] = { { ROUTINE, native_calls_long } };
    /* BSR.W ROUTINE; BRA.S * */
    static const uint16_t code[] = { 0x6100u, (uint16_t)(ROUTINE - ENTRY - 2u), 0x60FEu };
    m68k_t cpu;
    setup(&cpu, code, 3u);
    cpu.bus.read16 = seen_read16;
    g_halt_cpu = &cpu;
    g_seen_count = 0u;
    /* LONGC: 40 NOPs (160); MOVE.W $C00004,D1 (16); 40 NOPs; the read again; RTS */
    unsigned at = LONGC;
    for (unsigned pass = 0u; pass < 2u; pass++) {
        for (unsigned i = 0u; i < 40u; i++, at += 2u) put16(g_rom + at, 0x4E71u);
        put16(g_rom + at, 0x3239u);
        put16(g_rom + at + 2u, 0x00C0u);
        put16(g_rom + at + 4u, 0x0004u);
        at += 6u;
    }
    put16(g_rom + at, 0x4E75u);
    m68k_set_natives(&cpu, table, 1u);
    m68k_set_timing(&cpu, mode);
    (void)m68k_step(&cpu); /* the BSR: the native call */
    assert(!cpu.faulted && g_seen_count == 2u);
    const bool relaxed = mode != M68K_TIMING_EXACT;
    /* 30 + 160 instruction cycles before the first read: one delay owed. */
    assert(g_seen[0] == 190u + (relaxed ? 2u : 0u));
    /* 16 + 160 more before the second: 366 instruction cycles, two delays. */
    assert(g_seen[1] == 366u + (relaxed ? 4u : 0u));
    (void)m68k_run(&cpu, 300u);
    assert(!cpu.faulted);
    if (relaxed) {
        assert(cpu.delay_cycles_total == 2u * (cpu.insn_cycles_total / M68K_BULK_PERIOD));
    }
    assert(cpu.cycles == cpu.insn_cycles_total + cpu.delay_cycles_total);
}
static void test_call_relaxed_settles(void) {
    run_relaxed_settles(M68K_TIMING_BULK);
    run_relaxed_settles(M68K_TIMING_TRANSFER);
    run_relaxed_settles(M68K_TIMING_EXACT); /* refresh off in this setup: no delay */
}

/*
 * B6 of task 7: with a translated runner installed, 68000 code run from a
 * native routine uses it. The stand-in runner has one block, CALLEE.
 */
static unsigned g_blocks_run;
static uint32_t fake_aot_run(m68k_t *cpu, uint32_t max_cycles) {
    (void)max_cycles;
    if ((cpu->pc & 0x00FFFFFFu) != CALLEE) return 0u;
    /* CALLEE as translated code: MOVE.W #$1234,D2; MOVEQ #7,D3; RTS */
    cpu->d[2] = (cpu->d[2] & 0xFFFF0000u) | 0x1234u;
    cpu->d[3] = 7u;
    cpu->sr &= 0xFFF0u;
    cpu->pc = nat_r32(cpu, cpu->a[7]) & 0x00FFFFFFu;
    cpu->a[7] += 4u;
    cpu->cycles += 28u;
    cpu->instructions += 3u;
    g_blocks_run++;
    return 28u;
}
static void test_call_uses_translated_code(void) {
    m68k_t cpu;
    setup_call(&cpu, CALLEE);
    m68k_set_aot(&cpu, fake_aot_run);
    g_blocks_run = 0u;
    cpu.d[2] = 0xAAAA0000u;
    (void)m68k_step(&cpu);
    assert(!cpu.faulted && g_blocks_run == 1u && g_took == 28u);
    assert(cpu.d[2] == 0xAAAA1234u && cpu.d[3] == 7u && cpu.d[1] == 0x11u);
    assert(cpu.pc == ENTRY + 4u && cpu.a[7] == STACK);
    assert(cpu.cycles == 18u + 30u + 28u + 10u + 16u);
    /* Not translated (NESTED): the interpreter, which reaches the native through the hook. */
    setup_call(&cpu, NESTED);
    m68k_set_aot(&cpu, fake_aot_run);
    g_blocks_run = 0u;
    (void)m68k_step(&cpu);
    assert(!cpu.faulted && g_blocks_run == 0u && cpu.native_calls_total == 2u);
}

int main(void) {
    test_alignment();
    test_lookup();
    test_bsr_calls_native();
    test_bsr_short_and_jsr();
    test_without_table_or_entry();
    test_refresh_inside_the_routine();
    test_accessors();
    test_call_68k_subroutine();
    test_call_reaches_native();
    test_call_refresh_charged_once();
    test_call_never_returns();
    test_spend();
    test_spend_after_halt();
    test_resume_and_jsr();
    test_decline();
    test_call_relaxed_timing();
    test_call_relaxed_settles();
    test_call_uses_translated_code();
    puts("test_native: ok");
    return 0;
}
