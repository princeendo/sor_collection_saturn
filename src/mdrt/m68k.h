#ifndef MDRT_M68K_H
#define MDRT_M68K_H

#include <stdbool.h>
#include <stdint.h>

typedef uint8_t (*m68k_read8_fn)(void *ctx, uint32_t addr);
typedef uint16_t (*m68k_read16_fn)(void *ctx, uint32_t addr);
typedef uint32_t (*m68k_read32_fn)(void *ctx, uint32_t addr);
typedef void (*m68k_write8_fn)(void *ctx, uint32_t addr, uint8_t val);
typedef void (*m68k_write16_fn)(void *ctx, uint32_t addr, uint16_t val);
typedef void (*m68k_write32_fn)(void *ctx, uint32_t addr, uint32_t val);
typedef void (*m68k_irq_ack_fn)(void *ctx, uint8_t level);

typedef struct {
    m68k_read8_fn read8;
    m68k_read16_fn read16;
    m68k_read32_fn read32;
    m68k_write8_fn write8;
    m68k_write16_fn write16;
    m68k_write32_fn write32;
    m68k_irq_ack_fn irq_ack;
    void *bus_ctx;
    const uint8_t *fast_rom;
    uint32_t fast_rom_size;
    uint8_t *fast_wram;
} m68k_bus_t;

typedef struct m68k_s m68k_t;
typedef uint32_t (*m68k_aot_run_fn)(m68k_t *cpu, uint32_t max_cycles);

struct m68k_s {
    uint32_t d[8];
    uint32_t a[8];
    uint32_t pc;
    uint32_t usp;
    uint32_t ssp;
    uint16_t sr;
    uint8_t irq_level;
    bool stopped;
    bool faulted;
    uint16_t fault_opcode;
    uint32_t fault_pc;
    uint64_t cycles;
    uint64_t instructions;
    /*
     * Mega Drive bus refresh: when an instruction starts at or after
     * refresh_at, it is delayed 2 cycles and refresh_at moves to
     * refresh_period cycles later. A zero period disables the delay.
     */
    uint32_t refresh_period;
    uint64_t refresh_at;
    /*
     * Bus timing hooks. The current time is cycles + io_cycles: io_cycles
     * holds time not yet folded into cycles (inside an AOT block). Bus code
     * may move the time forward with m68k_halt_until (a DMA halt). Halts can
     * end between cycles; subcycle_units sub-cycles make one cycle and the
     * refresh deadline keeps its sub-cycle position (see m68k_refresh_shift).
     */
    uint32_t io_cycles;
    bool io_in_block;
    uint32_t io_refresh_shift;
    uint32_t subcycle_units;
    uint32_t refresh_slack;
    uint64_t refresh_adjusted_at;
    m68k_bus_t bus;
    m68k_aot_run_fn aot_run;
};

void m68k_init(m68k_t *cpu, const m68k_bus_t *bus);
void m68k_reset(m68k_t *cpu);
void m68k_set_irq(m68k_t *cpu, uint8_t level);
void m68k_set_aot(m68k_t *cpu, m68k_aot_run_fn fn);
uint32_t m68k_step(m68k_t *cpu);
uint32_t m68k_run(m68k_t *cpu, uint32_t target_cycles);

static inline uint64_t m68k_now(const m68k_t *cpu) {
    return cpu->cycles + cpu->io_cycles;
}

/*
 * Move the current time forward to new_now. shift is the number of sub-cycles
 * the true end time lies before new_now (0 when it falls on a cycle).
 */
void m68k_halt_until(m68k_t *cpu, uint64_t new_now, uint32_t shift);
void m68k_refresh_shift(m68k_t *cpu, uint64_t *deadline, uint32_t shift);

#endif
