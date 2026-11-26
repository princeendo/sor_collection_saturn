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

/* A word write to HALT_ADDR halts the CPU for HALT_CYCLES (a DMA stand-in). */
#define HALT_ADDR 0x200u
#define HALT_CYCLES 1000u
static m68k_t *g_halt_cpu;

static void bus_write16_halting(void *ctx, uint32_t addr, uint16_t val) {
    if ((addr & MEM_MASK) == HALT_ADDR && g_halt_cpu != NULL) {
        m68k_halt_until(g_halt_cpu, m68k_now(g_halt_cpu) + HALT_CYCLES, 0u);
    }
    bus_write16(ctx, addr, val);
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
        .write16 = bus_write16_halting,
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

/*
 * Time accounting: instruction and interrupt cycles are counted, halted
 * time is not, and in bulk mode the delay matches the counted time exactly.
 */
static void check_accounting(const m68k_t *cpu, uint64_t untimed) {
    assert(cpu->cycles == cpu->insn_cycles_total + cpu->delay_cycles_total + untimed);
    if (cpu->timing != M68K_TIMING_EXACT) {
        assert(cpu->delay_cycles_total == 2u * (cpu->insn_cycles_total / M68K_BULK_PERIOD));
    }
}

static void setup_mode_cpu(test_bus_t *tb, m68k_t *cpu, m68k_timing_t mode) {
    setup_nop_cpu(tb, cpu);
    cpu->refresh_period = 128u;
    m68k_set_timing(cpu, mode);
}

static void test_interrupt_counts_as_cpu_time(void) {
    static test_bus_t tb;
    m68k_t cpu;
    for (int mode = M68K_TIMING_EXACT; mode <= M68K_TIMING_BULK; mode++) {
        setup_mode_cpu(&tb, &cpu, (m68k_timing_t)mode);
        bus_write32(&tb, 31u * 4u, 0x8000u); /* level 7 autovector: NOPs */
        (void)m68k_run(&cpu, 3001u);
        m68k_set_irq(&cpu, 7u);
        (void)m68k_run(&cpu, 3001u);
        assert(cpu.pc > 0x8000u && cpu.pc < 0x9000u);
        assert(cpu.insn_cycles_total == 4u * cpu.instructions + 44u);
        check_accounting(&cpu, 0u);
    }
}

static void test_halt_in_bulk_run_is_not_counted(void) {
    static test_bus_t tb;
    m68k_t cpu;
    for (int mode = M68K_TIMING_EXACT; mode <= M68K_TIMING_BULK; mode++) {
        setup_mode_cpu(&tb, &cpu, (m68k_timing_t)mode);
        uint32_t pc = CODE_START + 200u; /* after 100 NOPs */
        bus_write16(&tb, pc, 0x31C0u);   /* MOVE.W D0,(HALT_ADDR).W: 12 cycles */
        bus_write16(&tb, pc + 2u, (uint16_t)HALT_ADDR);
        g_halt_cpu = &cpu;
        (void)m68k_run(&cpu, 13000u);
        g_halt_cpu = NULL;
        assert(cpu.pc > pc);
        assert(cpu.insn_cycles_total == 4u * (cpu.instructions - 1u) + 12u);
        check_accounting(&cpu, HALT_CYCLES);
    }
}

/*
 * A translated-code stand-in that runs nothing and checks each budget it is
 * given against the definition, using the CPU's true unsettled time.
 */
static uint64_t g_run_end;
static unsigned g_budget_calls;

static uint32_t aot_check_budget(m68k_t *cpu, uint32_t budget) {
    const uint64_t rem = g_run_end - cpu->cycles;
    const uint64_t carry = cpu->cycles - cpu->bulk_base + cpu->bulk_carry;
#define SETTLED(n) ((uint64_t)(n) + 2u * (((uint64_t)(n) + carry) / M68K_BULK_PERIOD))
    assert(SETTLED(budget) >= rem);
    assert(budget == 0u || SETTLED(budget - 1u) < rem);
#undef SETTLED
    g_budget_calls++;
    return 0u;
}

static void test_budget_after_entry_interrupt(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_bulk_cpu(&tb, &cpu);
    cpu.irq_on_run_only = true;
    bus_write32(&tb, 31u * 4u, 0x8000u);
    m68k_set_aot(&cpu, aot_check_budget);
    m68k_set_irq(&cpu, 7u);
    /* 44 acknowledge cycles leave 100 to go: the exact budget is 98, not 100. */
    g_budget_calls = 0u;
    g_run_end = cpu.cycles + 144u;
    (void)m68k_run(&cpu, 144u);
    assert(g_budget_calls > 0u);
    assert(cpu.insn_cycles_total == 4u * cpu.instructions + 44u);
    check_accounting(&cpu, 0u);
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

/* Opcodes after which transfer mode tests the budget (EXP-0035). */
static void test_is_test_point_table(void) {
    static const uint16_t yes[] = {
        0x6000u, 0x6700u, 0x51C8u, 0x4E75u, 0x4E73u, 0x4EB9u,
        0x4ED0u, 0x4E40u, 0x46FCu, 0x007Cu, 0x4E72u,
        0x6100u, 0x4E77u, 0x027Cu, 0x0A7Cu, 0x4E4Fu, 0x50C9u,
    };
    static const uint16_t no[] = {
        0x4E71u, 0x3080u, 0x4CDFu, 0x80FCu,
        0x44FCu, 0x003Cu, 0x4E76u, 0x4E70u, 0x4AFCu, 0x50C0u, 0x4E68u,
    };
    for (size_t i = 0u; i < sizeof(yes) / sizeof(yes[0]); i++) {
        assert(m68k_is_test_point(yes[i]));
    }
    for (size_t i = 0u; i < sizeof(no) / sizeof(no[0]); i++) {
        assert(!m68k_is_test_point(no[i]));
    }
}

/* 20 NOPs, then BRA.S back to the first. */
static void setup_nop_loop(test_bus_t *tb, m68k_t *cpu, m68k_timing_t mode) {
    setup_mode_cpu(tb, cpu, mode);
    bus_write16(tb, CODE_START + 40u, 0x60D6u);
}

static void test_transfer_runs_past_target_to_next_branch(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_nop_loop(&tb, &cpu, M68K_TIMING_TRANSFER);
    (void)m68k_run(&cpu, 10u);
    assert(cpu.instructions == 21u);
    assert(cpu.pc == CODE_START);
    /* Bulk would end after the third NOP, at 12 cycles; this run ends at 90. */
    assert(cpu.lateness_max == 78u);
    check_accounting(&cpu, 0u);
    setup_nop_loop(&tb, &cpu, M68K_TIMING_BULK);
    (void)m68k_run(&cpu, 10u);
    assert(cpu.instructions == 3u);
    assert(cpu.lateness_max == 0u);
}

static void test_transfer_sr_write_ends_run(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_mode_cpu(&tb, &cpu, M68K_TIMING_TRANSFER);
    bus_write16(&tb, CODE_START, 0x46FCu); /* MOVE #$2000,SR */
    bus_write16(&tb, CODE_START + 2u, 0x2000u);
    (void)m68k_run(&cpu, 1u);
    assert(cpu.instructions == 1u);
    assert(cpu.sr == 0x2000u);
}

/*
 * Bus requests: a word write to BREAK_ADDR ends the run, one to IRQ_ADDR
 * raises interrupt level 6 after one more instruction.
 */
#define BREAK_ADDR 0x202u
#define IRQ_ADDR 0x204u
/* DROP_ADDR drops the level at once; CHECK_ADDR raises 6 and asks for a check. */
#define DROP_ADDR 0x206u
#define CHECK_ADDR 0x208u
static m68k_t *g_event_cpu;

static void bus_write16_events(void *ctx, uint32_t addr, uint16_t val) {
    if ((addr & MEM_MASK) == BREAK_ADDR) {
        g_event_cpu->run_break = true;
    } else if ((addr & MEM_MASK) == IRQ_ADDR) {
        m68k_set_irq_delayed(g_event_cpu, 6u);
    } else if ((addr & MEM_MASK) == DROP_ADDR) {
        m68k_set_irq(g_event_cpu, 0u);
    } else if ((addr & MEM_MASK) == CHECK_ADDR) {
        m68k_set_irq(g_event_cpu, 6u);
        m68k_irq_check_now(g_event_cpu);
    }
    bus_write16(ctx, addr, val);
}

/* MOVE.W D0,(addr).W, NOP, NOP, BRA.S back to the MOVE. */
static void setup_event_loop(test_bus_t *tb, m68k_t *cpu, m68k_timing_t mode, uint16_t addr) {
    setup_mode_cpu(tb, cpu, mode);
    cpu->bus.write16 = bus_write16_events;
    g_event_cpu = cpu;
    bus_write16(tb, CODE_START, 0x31C0u);
    bus_write16(tb, CODE_START + 2u, addr);
    bus_write16(tb, CODE_START + 8u, 0x60F6u);
}

static void test_transfer_break_waits_for_test_point(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_event_loop(&tb, &cpu, M68K_TIMING_TRANSFER, BREAK_ADDR);
    (void)m68k_run(&cpu, 100000u);
    assert(cpu.run_break && cpu.instructions == 4u && cpu.pc == CODE_START);
    setup_event_loop(&tb, &cpu, M68K_TIMING_BULK, BREAK_ADDR);
    (void)m68k_run(&cpu, 100000u);
    assert(cpu.run_break && cpu.instructions == 1u);
}

/*
 * A delayed interrupt request waits for the next test point, then takes
 * effect after one more instruction, as it does after its own instruction
 * in the other modes; the interrupt is taken once.
 */
static void test_transfer_delayed_irq_waits_for_test_point(void) {
    static test_bus_t tb;
    m68k_t cpu;
    for (int mode = M68K_TIMING_BULK; mode <= M68K_TIMING_TRANSFER; mode++) {
        setup_event_loop(&tb, &cpu, (m68k_timing_t)mode, IRQ_ADDR);
        cpu.irq_on_run_only = true;
        cpu.sr = 0x2000u;
        bus_write32(&tb, 30u * 4u, 0x8000u); /* level 6 autovector */
        bus_write16(&tb, 0x8008u, 0x60FEu);  /* handler: 4 NOPs, BRA.S self */
        const uint32_t sp = cpu.a[7];
        (void)m68k_run(&cpu, 1u);
        assert(cpu.pc == 0x8000u && (cpu.sr & 0x0700u) == 0x0600u);
        assert(cpu.a[7] == sp - 6u);
        /* Transfer: MOVE, NOP, NOP, BRA, then the MOVE again. */
        assert(cpu.instructions == (mode == M68K_TIMING_TRANSFER ? 5u : 2u));
        assert(cpu.irq_event == 0u);
        assert(cpu.irq_deferred_lost_total == 0u);
        check_accounting(&cpu, 0u);
    }
}

/*
 * A delayed request that waits for the test point at a mask-raising SR write
 * takes no interrupt there, although it would have after its own
 * instruction: transfer mode counts it as lost.
 */
static void test_transfer_counts_lost_irq_request(void) {
    static test_bus_t tb;
    m68k_t cpu;
    for (int mode = M68K_TIMING_BULK; mode <= M68K_TIMING_TRANSFER; mode++) {
        setup_event_loop(&tb, &cpu, (m68k_timing_t)mode, IRQ_ADDR);
        bus_write16(&tb, CODE_START + 4u, 0x4E71u);  /* NOP */
        bus_write16(&tb, CODE_START + 6u, 0x46FCu);  /* MOVE #$2700,SR */
        bus_write16(&tb, CODE_START + 8u, 0x2700u);
        bus_write16(&tb, CODE_START + 10u, 0x60FEu); /* BRA.S self */
        cpu.irq_on_run_only = true;
        cpu.sr = 0x2000u;
        bus_write32(&tb, 30u * 4u, 0x8000u);
        (void)m68k_run(&cpu, 1u);
        if (mode == M68K_TIMING_TRANSFER) {
            assert(cpu.pc == CODE_START + 10u && cpu.irq_level == 6u);
            assert(cpu.irq_deferred_lost_total == 1u);
        } else {
            assert(cpu.pc == 0x8000u);
            assert(cpu.irq_deferred_lost_total == 0u);
        }
    }
}

/*
 * A delayed request whose next instruction is the SR write that raises the
 * mask takes no interrupt in any mode: nothing is lost.
 */
static void test_transfer_request_before_mask_write_is_not_lost(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_event_loop(&tb, &cpu, M68K_TIMING_TRANSFER, IRQ_ADDR);
    bus_write16(&tb, CODE_START + 4u, 0x46FCu);  /* MOVE #$2700,SR */
    bus_write16(&tb, CODE_START + 6u, 0x2700u);
    bus_write16(&tb, CODE_START + 8u, 0x60FEu);  /* BRA.S self */
    cpu.irq_on_run_only = true;
    cpu.sr = 0x2000u;
    bus_write32(&tb, 30u * 4u, 0x8000u);
    (void)m68k_run(&cpu, 1u);
    assert(cpu.pc == CODE_START + 8u && cpu.irq_level == 6u);
    assert(cpu.irq_deferred_lost_total == 0u);
}

/* Writes a program of words at CODE_START for an event loop CPU. */
static void put_code(test_bus_t *tb, const uint16_t *words, size_t n) {
    for (size_t i = 0u; i < n; i++) {
        bus_write16(tb, CODE_START + 2u * (uint32_t)i, words[i]);
    }
}

static void setup_irq_cpu(test_bus_t *tb, m68k_t *cpu, m68k_timing_t mode, uint16_t sr) {
    setup_event_loop(tb, cpu, mode, IRQ_ADDR);
    cpu->irq_on_run_only = true;
    cpu->sr = sr;
    bus_write32(tb, 30u * 4u, 0x8000u);
    bus_write16(tb, 0x8000u, 0x60FEu); /* handler: BRA.S self */
}

/*
 * With the mask at 7, V-Int is enabled (a delayed request), then disabled
 * (level 0 at once), then the mask is lowered. The device no longer raises
 * the level when the request is served, so no mode takes an interrupt; in
 * the mirror case the level is still raised and the interrupt is taken.
 */
static void test_transfer_delayed_request_follows_level(void) {
    static test_bus_t tb;
    m68k_t cpu;
    static const uint16_t dropped[] = {
        0x31C0u, IRQ_ADDR, 0x4E71u, 0x31C0u, DROP_ADDR, 0x46FCu, 0x2000u, 0x60FEu,
    };
    static const uint16_t raised[] = {
        0x31C0u, IRQ_ADDR, 0x4E71u, 0x4E71u, 0x46FCu, 0x2000u, 0x60FEu,
    };
    for (int mode = M68K_TIMING_EXACT; mode <= M68K_TIMING_TRANSFER; mode++) {
        setup_irq_cpu(&tb, &cpu, (m68k_timing_t)mode, 0x2700u);
        put_code(&tb, dropped, sizeof(dropped) / sizeof(dropped[0]));
        (void)m68k_run(&cpu, 200u);
        assert(cpu.pc == CODE_START + 14u && cpu.irq_level == 0u);
        assert((cpu.sr & 0x0700u) == 0u);
        setup_irq_cpu(&tb, &cpu, (m68k_timing_t)mode, 0x2700u);
        put_code(&tb, raised, sizeof(raised) / sizeof(raised[0]));
        (void)m68k_run(&cpu, 200u);
        assert(cpu.pc == 0x8000u && (cpu.sr & 0x0700u) == 0x0600u);
    }
}

/* irq_wait stand-in recording the acknowledge time. */
static uint64_t g_ack_at;
static uint32_t irq_wait_record(void *ctx, uint64_t at) {
    (void)ctx;
    g_ack_at = at;
    return 0u;
}

/*
 * The acknowledge time of a served request: the request's own time in exact
 * mode; in the relaxed modes the settled time of the boundary serving it,
 * which in transfer mode is the test point after two NOPs (EXP-0035).
 */
static void test_relaxed_ack_time_is_serving_boundary(void) {
    static test_bus_t tb;
    m68k_t cpu;
    for (uint16_t addr = IRQ_ADDR; addr <= CHECK_ADDR; addr = (uint16_t)(addr + 4u)) {
        for (int mode = M68K_TIMING_EXACT; mode <= M68K_TIMING_TRANSFER; mode++) {
            setup_irq_cpu(&tb, &cpu, (m68k_timing_t)mode, 0x2000u);
            bus_write16(&tb, CODE_START + 2u, addr); /* MOVE, NOP, NOP, BRA */
            cpu.bus.irq_wait = irq_wait_record;
            const uint64_t start = cpu.cycles;
            g_ack_at = UINT64_MAX;
            (void)m68k_run(&cpu, 1u);
            assert(cpu.pc == 0x8000u);
            if (mode == M68K_TIMING_TRANSFER) {
                assert(g_ack_at == start + 12u + 4u + 4u + 10u);
            } else if (mode == M68K_TIMING_BULK) {
                assert(g_ack_at == start + 12u);
            } else if (addr == CHECK_ADDR) {
                assert(g_ack_at == cpu.irq_event_at && g_ack_at < start + 12u);
            }
        }
    }
}

/* A DMA halt inside the late stretch of a run is not lateness. */
static void test_transfer_lateness_excludes_halt(void) {
    static test_bus_t tb;
    m68k_t cpu;
    setup_mode_cpu(&tb, &cpu, M68K_TIMING_TRANSFER);
    bus_write16(&tb, CODE_START + 6u, 0x31C0u); /* after 3 NOPs: MOVE.W D0,(HALT_ADDR).W */
    bus_write16(&tb, CODE_START + 8u, (uint16_t)HALT_ADDR);
    bus_write16(&tb, CODE_START + 42u, 0x60D4u); /* after 16 more NOPs: BRA.S start */
    g_halt_cpu = &cpu;
    (void)m68k_run(&cpu, 10u);
    g_halt_cpu = NULL;
    assert(cpu.pc == CODE_START && cpu.instructions == 21u);
    /* Bulk would end at 12; then MOVE 12, 16 NOPs 64, BRA 10. */
    assert(cpu.lateness_max == 86u);
    check_accounting(&cpu, HALT_CYCLES);
}

/*
 * Static test points (EXP-0035): in transfer mode a run past its target
 * stops at a listed address, before the instruction there; the table is
 * ignored in the other modes and kept by a reset.
 */
static void test_transfer_stops_at_static_test_point(void) {
    static test_bus_t tb;
    m68k_t cpu;
    static const uint32_t points[] = { CODE_START + 16u, CODE_START + 30u };
    setup_nop_loop(&tb, &cpu, M68K_TIMING_TRANSFER);
    m68k_set_test_points(&cpu, points, 2u);
    m68k_reset(&cpu);
    assert(cpu.test_points == points && cpu.test_point_count == 2u);
    (void)m68k_run(&cpu, 10u);
    /* Bulk would end after the third NOP, at 12; it stops before the ninth. */
    assert(cpu.pc == CODE_START + 16u && cpu.instructions == 8u);
    assert(cpu.lateness_max == 20u && !cpu.between_test_points);
    check_accounting(&cpu, 0u);
    /* Passing a listed address before the target does not end the run. */
    (void)m68k_run(&cpu, 100u);
    assert(cpu.pc == CODE_START + 30u && cpu.instructions == 8u + 12u + 1u + 15u);
    /* No table: on to the BRA, as before. */
    setup_nop_loop(&tb, &cpu, M68K_TIMING_TRANSFER);
    m68k_set_test_points(&cpu, NULL, 0u);
    (void)m68k_run(&cpu, 10u);
    assert(cpu.pc == CODE_START && cpu.instructions == 21u && cpu.lateness_max == 78u);
    /* Bulk and exact ignore the table: runs end as they do without one. */
    for (int mode = M68K_TIMING_EXACT; mode <= M68K_TIMING_BULK; mode++) {
        static test_bus_t tb2;
        m68k_t plain;
        setup_nop_loop(&tb2, &plain, (m68k_timing_t)mode);
        setup_nop_loop(&tb, &cpu, (m68k_timing_t)mode);
        m68k_set_test_points(&cpu, points, 2u);
        for (uint32_t run = 1u; run < 300u; run += 7u) {
            (void)m68k_run(&plain, run);
            (void)m68k_run(&cpu, run);
            assert(cpu.pc == plain.pc && cpu.instructions == plain.instructions);
            assert(cpu.cycles == plain.cycles);
        }
        assert(cpu.lateness_max == 0u);
    }
}

/* A bus break and a delayed interrupt request are served at a listed address. */
static void test_transfer_serves_requests_at_static_test_point(void) {
    static test_bus_t tb;
    m68k_t cpu;
    static const uint32_t points[] = { CODE_START + 6u };
    setup_event_loop(&tb, &cpu, M68K_TIMING_TRANSFER, BREAK_ADDR);
    m68k_set_test_points(&cpu, points, 1u);
    (void)m68k_run(&cpu, 100000u);
    assert(cpu.run_break && cpu.instructions == 2u && cpu.pc == CODE_START + 6u);
    /* MOVE raises the request, NOP; at the listed NOP it is served: that
     * NOP runs, then the interrupt is taken. */
    setup_irq_cpu(&tb, &cpu, M68K_TIMING_TRANSFER, 0x2000u);
    m68k_set_test_points(&cpu, points, 1u);
    (void)m68k_run(&cpu, 1u);
    assert(cpu.pc == 0x8000u && cpu.instructions == 3u && cpu.irq_event == 0u);
    assert(cpu.irq_deferred_lost_total == 0u);
    check_accounting(&cpu, 0u);
}

int main(void) {
    test_exact_is_default();
    test_bulk_nop_run_lands_on_target();
    test_bulk_rate();
    test_bulk_carry_across_runs();
    test_halt_earns_no_delay();
    test_reset_keeps_timing();
    test_bulk_budget_is_exact();
    test_interrupt_counts_as_cpu_time();
    test_halt_in_bulk_run_is_not_counted();
    test_budget_after_entry_interrupt();
    test_is_test_point_table();
    test_transfer_runs_past_target_to_next_branch();
    test_transfer_sr_write_ends_run();
    test_transfer_break_waits_for_test_point();
    test_transfer_delayed_irq_waits_for_test_point();
    test_transfer_counts_lost_irq_request();
    test_transfer_request_before_mask_write_is_not_lost();
    test_transfer_lateness_excludes_halt();
    test_transfer_delayed_request_follows_level();
    test_relaxed_ack_time_is_serving_boundary();
    test_transfer_stops_at_static_test_point();
    test_transfer_serves_requests_at_static_test_point();
    printf("All m68k timing tests passed.\n");
    return 0;
}
