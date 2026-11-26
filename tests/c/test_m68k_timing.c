#include "m68k.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

#define MEM_SIZE (64u * 1024u)
#define MEM_MASK (MEM_SIZE - 1u)
#define CODE_START 0x400u

typedef struct {
    uint8_t mem[MEM_SIZE];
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
    return ((uint32_t)bus_read16(ctx, addr) << 16) | bus_read16(ctx, addr + 2u);
}

static void bus_write8(void *ctx, uint32_t addr, uint8_t val) {
    test_bus_t *b = (test_bus_t *)ctx;
    b->mem[addr & MEM_MASK] = val;
}

static void bus_write16(void *ctx, uint32_t addr, uint16_t val) {
    bus_write8(ctx, addr, (uint8_t)(val >> 8));
    bus_write8(ctx, addr + 1u, (uint8_t)(val & 0xFFu));
}

static void bus_write32(void *ctx, uint32_t addr, uint32_t val) {
    bus_write16(ctx, addr, (uint16_t)(val >> 16));
    bus_write16(ctx, addr + 2u, (uint16_t)(val & 0xFFFFu));
}

/* A flat bus whose code from CODE_START on is all NOP (4 cycles). */
static void setup_nop_cpu(test_bus_t *tb, m68k_t *cpu) {
    memset(tb, 0, sizeof(*tb));
    for (uint32_t a = CODE_START; a < MEM_SIZE; a += 2u) {
        bus_write16(tb, a, 0x4E71u);
    }
    bus_write32(tb, 0u, 0x300u);
    bus_write32(tb, 4u, CODE_START);
    m68k_bus_t bus = {
        .read8 = bus_read8,
        .read16 = bus_read16,
        .read32 = bus_read32,
        .write8 = bus_write8,
        .write16 = bus_write16,
        .write32 = bus_write32,
        .bus_ctx = tb,
    };
    m68k_init(cpu, &bus);
    m68k_reset(cpu);
}

static void setup_bulk_cpu(test_bus_t *tb, m68k_t *cpu) {
    setup_nop_cpu(tb, cpu);
    cpu->refresh_period = 128u;
    m68k_set_timing(cpu, M68K_TIMING_BULK);
}

static void test_exact_is_default(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_nop_cpu(&tb, &cpu);
    assert(cpu.timing == M68K_TIMING_EXACT);
}

static void test_bulk_nop_run_lands_on_target(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    (void)m68k_run(&cpu, 13000u);
    assert(cpu.refresh_period == 0u);
    assert(cpu.instructions == 3200u);
    assert(cpu.cycles >= 13000u && cpu.cycles <= 13004u);
}

static void test_bulk_rate(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    (void)m68k_run(&cpu, 13000u);
    assert(cpu.delay_cycles_total == 200u);
    assert(cpu.insn_cycles_total == 12800u);
}

static void test_bulk_carry_across_runs(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    for (unsigned i = 0u; i < 130u; i++) {
        (void)m68k_run(&cpu, 100u);
    }
    assert(cpu.insn_cycles_total > 128u * 100u);
    assert(cpu.delay_cycles_total == 2u * (cpu.insn_cycles_total / 128u));
}

static void test_halt_earns_no_delay(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    m68k_halt_until(&cpu, cpu.cycles + 1280u, 0u);
    assert(m68k_bulk_settle(&cpu, m68k_now(&cpu)) == 0u);
}

static void test_reset_keeps_timing(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    m68k_reset(&cpu);
    assert(cpu.timing == M68K_TIMING_BULK);
}

/* The budget is the least n with n + 2 * floor((n + carry) / PERIOD) >= remaining. */
static void test_bulk_budget_is_exact(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    for (uint32_t carry = 0u; carry < M68K_BULK_PERIOD; carry += 7u) {
        cpu.bulk_carry = carry;
        for (uint32_t rem = 0u; rem < 2000u; rem++) {
            uint32_t n = m68k_bulk_budget(&cpu, rem);
            uint32_t f = n + 2u * ((n + carry) / M68K_BULK_PERIOD);
            assert(f >= rem);
            if (n > 0u) {
                uint32_t g = (n - 1u) + 2u * ((n - 1u + carry) / M68K_BULK_PERIOD);
                assert(g < rem);
            }
        }
    }
}

int main(void) {
    test_exact_is_default();
    test_bulk_nop_run_lands_on_target();
    test_bulk_rate();
    test_bulk_carry_across_runs();
    test_halt_earns_no_delay();
    test_reset_keeps_timing();
    test_bulk_budget_is_exact();
    printf("All m68k timing tests passed.\n");
    return 0;
}
