#ifndef MDRT_M68K_AOT_H
#define MDRT_M68K_AOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m68k.h"
#include "mdrt_profile.h"

/*
 * The m68k_timing_t mode the including code was generated for (EXP-0035):
 * generated code defines it before this header. Exact by default.
 */
#ifndef AOT_TIMING
#define AOT_TIMING 0
#endif

#define AOT_SR_C        0x0001u
#define AOT_SR_V        0x0002u
#define AOT_SR_Z        0x0004u
#define AOT_SR_N        0x0008u
#define AOT_SR_X        0x0010u
#define AOT_SR_CCR_MASK 0x001Fu
#define AOT_SR_S        0x2000u

#if defined(__GNUC__) || defined(__clang__)
typedef uint16_t __attribute__((__may_alias__)) aot_u16_alias_t;
typedef uint32_t __attribute__((__may_alias__)) aot_u32_alias_t;
#define AOT_HELPER static __attribute__((__noinline__, __unused__))
#define AOT_INLINE static inline __attribute__((__always_inline__, __unused__))
#define AOT_LIKELY(x) __builtin_expect(!!(x), 1)
#define AOT_UNLIKELY(x) __builtin_expect(!!(x), 0)
#else
#define AOT_HELPER static
#define AOT_INLINE static inline
#define AOT_LIKELY(x) (x)
#define AOT_UNLIKELY(x) (x)
#endif

#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
#define AOT_BIG_ENDIAN 1
#else
#define AOT_BIG_ENDIAN 0
#endif

static inline uint16_t aot_be_r16(const uint8_t *p) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 1u) == 0u) {
        return *(const aot_u16_alias_t *)(const void *)p;
    }
#endif
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static inline void aot_be_w16(uint8_t *p, uint16_t val) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 1u) == 0u) {
        *(aot_u16_alias_t *)(void *)p = val;
        return;
    }
#endif
    p[0] = (uint8_t)(val >> 8);
    p[1] = (uint8_t)(val & 0xFFu);
}

static inline uint32_t aot_be_r32(const uint8_t *p) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 3u) == 0u) {
        return *(const aot_u32_alias_t *)(const void *)p;
    }
    if (((uintptr_t)p & 1u) == 0u) {
        return ((uint32_t)*(const aot_u16_alias_t *)(const void *)p << 16) |
               *(const aot_u16_alias_t *)(const void *)(p + 2u);
    }
#endif
    return ((uint32_t)aot_be_r16(p) << 16) | aot_be_r16(p + 2u);
}

static inline void aot_be_w32(uint8_t *p, uint32_t val) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 3u) == 0u) {
        *(aot_u32_alias_t *)(void *)p = val;
        return;
    }
    if (((uintptr_t)p & 1u) == 0u) {
        *(aot_u16_alias_t *)(void *)p = (uint16_t)(val >> 16);
        *(aot_u16_alias_t *)(void *)(p + 2u) = (uint16_t)val;
        return;
    }
#endif
    aot_be_w16(p, (uint16_t)(val >> 16));
    aot_be_w16(p + 2u, (uint16_t)val);
}

/*
 * Inline work RAM path of translated code (EXP-0025). A 32-bit 68000
 * address is in work RAM when bits 23..21 are set (0xE00000-0xFFFFFF). Word
 * and long accesses also need an even address, and a long must not wrap
 * past 0xFFFFFF; anything else takes the out-of-line helpers. The runtime
 * supplies a 4-byte aligned fast_wram (checked in m68k_aot_run).
 */
#define AOT_WRAM_OK8(a) (((~(a)) & 0x00E00000u) == 0u)
#define AOT_WRAM_OK16(a) (((~(a)) & 0x00E00001u) == 1u)
#define AOT_WRAM_OK32(a) (((~((a) & ((a) + 2u))) & 0x00E00001u) == 1u)

static inline uint32_t aot_wr8(const uint8_t *wram, uint32_t a) {
    return wram[a & 0xFFFFu];
}

static inline uint32_t aot_wr16(const uint8_t *wram, uint32_t a) {
    const uint8_t *p = wram + (a & 0xFFFFu);
#if AOT_BIG_ENDIAN
    return *(const aot_u16_alias_t *)(const void *)p;
#else
    return ((uint32_t)p[0] << 8) | p[1];
#endif
}

static inline uint32_t aot_wr32(const uint8_t *wram, uint32_t a) {
    const uint8_t *p = wram + (a & 0xFFFFu);
#if AOT_BIG_ENDIAN
    if (((uintptr_t)p & 3u) == 0u) {
        return *(const aot_u32_alias_t *)(const void *)p;
    }
    return ((uint32_t)*(const aot_u16_alias_t *)(const void *)p << 16) |
           *(const aot_u16_alias_t *)(const void *)(p + 2u);
#else
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
#endif
}

static inline void aot_ww8(uint8_t *wram, uint32_t a, uint32_t val) {
    wram[a & 0xFFFFu] = (uint8_t)val;
}

static inline void aot_ww16(uint8_t *wram, uint32_t a, uint32_t val) {
    uint8_t *p = wram + (a & 0xFFFFu);
#if AOT_BIG_ENDIAN
    *(aot_u16_alias_t *)(void *)p = (uint16_t)val;
#else
    p[0] = (uint8_t)(val >> 8);
    p[1] = (uint8_t)val;
#endif
}

static inline void aot_ww32(uint8_t *wram, uint32_t a, uint32_t val) {
    uint8_t *p = wram + (a & 0xFFFFu);
#if AOT_BIG_ENDIAN
    if (((uintptr_t)p & 3u) == 0u) {
        *(aot_u32_alias_t *)(void *)p = val;
        return;
    }
    *(aot_u16_alias_t *)(void *)p = (uint16_t)(val >> 16);
    *(aot_u16_alias_t *)(void *)(p + 2u) = (uint16_t)val;
#else
    p[0] = (uint8_t)(val >> 24);
    p[1] = (uint8_t)(val >> 16);
    p[2] = (uint8_t)(val >> 8);
    p[3] = (uint8_t)val;
#endif
}

/*
 * The low word or byte of a data register as an lvalue: a narrow store
 * replaces the load, mask, merge and store of the full register.
 */
#if AOT_BIG_ENDIAN
#define AOT_DW(n) (((aot_u16_alias_t *)(void *)&cpu->d[n])[1])
#define AOT_DB(n) (((uint8_t *)(void *)&cpu->d[n])[3])
#else
#define AOT_DW(n) (((aot_u16_alias_t *)(void *)&cpu->d[n])[0])
#define AOT_DB(n) (((uint8_t *)(void *)&cpu->d[n])[0])
#endif

static inline bool aot_irq_ready(const m68k_t *cpu) {
    uint8_t mask = (uint8_t)((cpu->sr >> 8) & 7u);
    return cpu->irq_level != 0u && (cpu->irq_level == 7u || cpu->irq_level > mask);
}

/*
 * Leave the block after an MMIO access that raised an interrupt event or
 * halted the CPU to a time between cycles (aot_finish then moves the refresh
 * deadline before the next instruction checks it).
 */
static inline bool aot_io_break(const m68k_t *cpu) {
    /* Bitwise form of the conditions so translated code branches once. */
    uint32_t mask = (cpu->sr >> 8) & 7u;
    uint32_t lvl = cpu->irq_level;
    uint32_t ready = (uint32_t)(lvl > mask) | (uint32_t)(lvl == 7u);
    return ((uint32_t)cpu->irq_event | cpu->io_refresh_shift | (uint32_t)cpu->run_break |
            (ready & (uint32_t)!cpu->irq_on_run_only)) != 0u;
}

#if AOT_TIMING != 0
/*
 * Bulk timing (EXP-0035). Before a bus access at block time cyc, charge the
 * delay owed for the time run so far, as the interpreter does between
 * instructions. The delay goes into cpu->cycles, so the block's time
 * (cpu->cycles + cyc) stays current while cyc keeps counting time that
 * earns delay, which the region's budget is measured in. aot_bulk_at is the
 * time the last bus access ended: a later access at that same time belongs
 * to the same instruction, and the interpreter settles that instruction's
 * wait states only after it, so it settles nothing. This holds because each
 * instruction adds its cycles, at least 4, after its accesses, which are
 * passed its start time (the generator's _expand_mem). Transfer timing
 * moves budget tests, not accesses or settles.
 */
static inline void aot_bulk_settle(m68k_t *cpu, uint32_t cyc) {
    const uint64_t now = cpu->cycles + cyc;
    if (now != cpu->aot_bulk_at) {
        cpu->cycles += m68k_bulk_settle(cpu, now);
    }
}
#define AOT_BULK_SETTLE(cyc) aot_bulk_settle(cpu, (cyc))
#define AOT_BULK_END(cyc) (cpu->aot_bulk_at = cpu->cycles + (cyc))

/* The settled time at block time t, without settling: a kernel's device time. */
static inline uint32_t aot_bulk_time(const m68k_t *cpu, uint32_t t) {
    const uint64_t now = cpu->cycles + t;
    return (uint32_t)(now + 2u * ((now - cpu->bulk_base + cpu->bulk_carry) / M68K_BULK_PERIOD));
}
#else
#define AOT_BULK_SETTLE(cyc) ((void)0)
#define AOT_BULK_END(cyc) ((void)0)
#endif

/*
 * Memory helpers take the block's elapsed cycles. Only the MMIO path uses
 * them: it publishes the instruction start time in io_cycles for the bus.
 * Writes return the elapsed cycles, which a DMA halt may have advanced,
 * and set cpu->aot_brk like the out-of-line reads below.
 * Check work RAM before ROM: Stage 1 reads hit work RAM ~4x as often.
 */
static inline bool aot_r8_fast(const m68k_t *cpu, uint32_t a, uint8_t *out) {
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        *out = cpu->bus.fast_wram[a & 0xFFFFu];
        return true;
    }
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        *out = cpu->bus.fast_rom[a];
        return true;
    }
    return false;
}

static inline bool aot_r16_fast(const m68k_t *cpu, uint32_t a, uint16_t *out) {
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            *out = aot_be_r16(cpu->bus.fast_wram + off);
        } else {
            *out = (uint16_t)(((uint16_t)cpu->bus.fast_wram[0xFFFFu] << 8) | cpu->bus.fast_wram[0]);
        }
        return true;
    }
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        if ((a + 1u) < cpu->bus.fast_rom_size) {
            *out = aot_be_r16(cpu->bus.fast_rom + a);
        } else {
            *out = (uint16_t)(((uint16_t)cpu->bus.fast_rom[a] << 8) | 0xFFu);
        }
        return true;
    }
    return false;
}

static inline bool aot_r32_fast(const m68k_t *cpu, uint32_t a, uint32_t *out) {
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            *out = aot_be_r32(cpu->bus.fast_wram + off);
            return true;
        }
        return false;
    }
    if ((a + 3u) < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        *out = aot_be_r32(cpu->bus.fast_rom + a);
        return true;
    }
    return false;
}

AOT_HELPER uint8_t aot_r8(m68k_t *cpu, uint32_t addr, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    uint8_t fv;
    if (aot_r8_fast(cpu, a, &fv)) {
        return fv;
    }
    AOT_BULK_SETTLE(cyc);
    cpu->io_cycles = cyc;
    uint8_t v = cpu->bus.read8(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    AOT_BULK_END(cyc);
    return v;
}

AOT_HELPER uint16_t aot_r16(m68k_t *cpu, uint32_t addr, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    uint16_t fv;
    if (aot_r16_fast(cpu, a, &fv)) {
        return fv;
    }
    AOT_BULK_SETTLE(cyc);
    cpu->io_cycles = cyc;
    uint16_t v = cpu->bus.read16(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    AOT_BULK_END(cyc);
    return v;
}

AOT_HELPER uint32_t aot_r32(m68k_t *cpu, uint32_t addr, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    uint32_t fv;
    if (aot_r32_fast(cpu, a, &fv)) {
        return fv;
    }
    AOT_BULK_SETTLE(cyc);
    cpu->io_cycles = cyc;
    uint32_t v = cpu->bus.read32(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    AOT_BULK_END(cyc);
    return v;
}

/*
 * Out-of-line reads for addresses the inline path rejects: ROM, odd or
 * wrapping work RAM, and MMIO. They leave the block's elapsed cycles in
 * cpu->aot_cyc (bus wait states advance it) and set cpu->aot_brk when the
 * access raised a condition that ends the block (see aot_io_break).
 */
#define AOT_READS(name, fast_fn, val_t, bus_read)                               \
    AOT_HELPER uint32_t name(m68k_t *cpu, uint32_t addr, uint32_t cyc) {        \
        uint32_t a = addr & 0x00FFFFFFu;                                        \
        val_t fv;                                                               \
        if (fast_fn(cpu, a, &fv)) {                                             \
            cpu->aot_cyc = cyc;                                                 \
            cpu->aot_brk = false;                                               \
            return fv;                                                          \
        }                                                                       \
        AOT_BULK_SETTLE(cyc);                                                   \
        cpu->io_cycles = cyc;                                                   \
        uint32_t v = cpu->bus.bus_read(cpu->bus.bus_ctx, a);                    \
        cpu->aot_cyc = cpu->io_cycles;                                          \
        cpu->io_cycles = 0u;                                                    \
        AOT_BULK_END(cpu->aot_cyc);                                             \
        cpu->aot_brk = aot_io_break(cpu);                                       \
        return v;                                                               \
    }

AOT_READS(aot_r8s, aot_r8_fast, uint8_t, read8)
AOT_READS(aot_r16s, aot_r16_fast, uint16_t, read16)
AOT_READS(aot_r32s, aot_r32_fast, uint32_t, read32)

/*
 * Transfer timing: publish the index of the instruction making an
 * out-of-line bus access, for irq_deferred_lost_total (m68k_t.aot_insn_index).
 * A diagnostic: host builds define MDRT_IRQ_LOST; elsewhere it compiles away,
 * keeping the stores out of the cold stubs between hot blocks.
 */
#ifdef MDRT_IRQ_LOST
#define AOT_INSN_INDEX(n) (cpu->aot_insn_index = (n))
#else
#define AOT_INSN_INDEX(n) ((void)0)
#endif

/*
 * After an out-of-line access: adopt its time, and end the block if asked.
 * A zero budget makes the next budget test leave: before the next segment
 * in exact and bulk timing, after the next test point in transfer timing,
 * whose generated code tests the budget only there (EXP-0035).
 */
#if AOT_TIMING == 0
#define AOT_SLOW_BRK()                             \
    do {                                           \
        if (cpu->aot_brk) {                        \
            budget = 0u;                           \
            lim = 0u;                              \
        }                                          \
    } while (0)
#else
#define AOT_SLOW_BRK()                             \
    do {                                           \
        if (cpu->aot_brk) {                        \
            budget = 0u;                           \
        }                                          \
    } while (0)
#endif

#define AOT_SLOW_TAIL()                            \
    do {                                           \
        cyc = cpu->aot_cyc;                        \
        AOT_SLOW_BRK();                            \
    } while (0)

/* Publish the time for an MMIO write and adopt any DMA halt it causes. */
#define AOT_IO_WRITE(call)                         \
    do {                                           \
        cpu->io_cycles = cyc;                      \
        cpu->io_in_block = true;                   \
        call;                                      \
        cpu->io_in_block = false;                  \
        cyc = cpu->io_cycles;                      \
        cpu->io_cycles = 0u;                       \
    } while (0)

AOT_HELPER uint32_t aot_w8(m68k_t *cpu, uint32_t addr, uint8_t val, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        cpu->bus.fast_wram[a & 0xFFFFu] = val;
        cpu->aot_brk = false;
        return cyc;
    }
    AOT_BULK_SETTLE(cyc);
    AOT_IO_WRITE(cpu->bus.write8(cpu->bus.bus_ctx, a, val));
    AOT_BULK_END(cyc);
    cpu->aot_brk = aot_io_break(cpu);
    return cyc;
}

AOT_HELPER uint32_t aot_w16(m68k_t *cpu, uint32_t addr, uint16_t val, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        cpu->aot_brk = false;
        if (off != 0xFFFFu) {
            aot_be_w16(cpu->bus.fast_wram + off, val);
            return cyc;
        }
        cpu->bus.fast_wram[0xFFFFu] = (uint8_t)(val >> 8);
        cpu->bus.fast_wram[0] = (uint8_t)(val & 0xFFu);
        return cyc;
    }
    AOT_BULK_SETTLE(cyc);
    if (cpu->bus.quick_write16 != NULL &&
        cpu->bus.quick_write16(cpu->bus.bus_ctx, a, val, (uint32_t)cpu->cycles + cyc)) {
        AOT_BULK_END(cyc);
        cpu->aot_brk = false;
        return cyc;
    }
    AOT_IO_WRITE(cpu->bus.write16(cpu->bus.bus_ctx, a, val));
    AOT_BULK_END(cyc);
    cpu->aot_brk = aot_io_break(cpu);
    return cyc;
}

AOT_HELPER uint32_t aot_w32(m68k_t *cpu, uint32_t addr, uint32_t val, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            aot_be_w32(cpu->bus.fast_wram + off, val);
            cpu->aot_brk = false;
            return cyc;
        }
        cyc = aot_w16(cpu, a, (uint16_t)(val >> 16), cyc);
        return aot_w16(cpu, a + 2u, (uint16_t)(val & 0xFFFFu), cyc);
    }
    AOT_BULK_SETTLE(cyc);
    if (cpu->bus.quick_write16 != NULL &&
        cpu->bus.quick_write16(cpu->bus.bus_ctx, a, (uint16_t)(val >> 16),
                               (uint32_t)cpu->cycles + cyc)) {
        /*
         * A quick first word changed nothing but the device, so the second
         * word is a 16-bit write at the same time, still inside a long
         * move (it may be another port, such as the VDP control port).
         */
        AOT_BULK_END(cyc);
        cpu->io_long_move = true;
        cyc = aot_w16(cpu, a + 2u, (uint16_t)val, cyc);
        cpu->io_long_move = false;
        return cyc;
    }
    cpu->io_long_move = true;
    AOT_IO_WRITE(cpu->bus.write32(cpu->bus.bus_ctx, a, val));
    cpu->io_long_move = false;
    AOT_BULK_END(cyc);
    cpu->aot_brk = aot_io_break(cpu);
    return cyc;
}

AOT_HELPER void aot_nz(m68k_t *cpu, uint32_t val, uint8_t sz) {
    uint32_t mask = (sz == 1u) ? 0xFFu : ((sz == 2u) ? 0xFFFFu : 0xFFFFFFFFu);
    uint32_t msb = (sz == 1u) ? 0x80u : ((sz == 2u) ? 0x8000u : 0x80000000u);
    uint32_t v = val & mask;
    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(AOT_SR_N | AOT_SR_Z | AOT_SR_V | AOT_SR_C));
    if (v & msb) sr |= AOT_SR_N;
    if (v == 0u) sr |= AOT_SR_Z;
    cpu->sr = sr;
}

/* Set N and Z from a result, clear V and C, keep X (inline: EXP-0022). */
#define AOT_NZ_INLINE(name, type, msb)                                          \
    static inline void name(m68k_t *cpu, uint32_t val) {                        \
        const type v = (type)val;                                               \
        uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(AOT_SR_N | AOT_SR_Z |    \
                                                       AOT_SR_V | AOT_SR_C));   \
        if (v == 0u) sr |= AOT_SR_Z;                                            \
        if ((v & (msb)) != 0u) sr |= AOT_SR_N;                                  \
        cpu->sr = sr;                                                           \
    }
AOT_NZ_INLINE(aot_nz_b, uint8_t, 0x80u)
AOT_NZ_INLINE(aot_nz_w, uint16_t, 0x8000u)
AOT_NZ_INLINE(aot_nz_l, uint32_t, 0x80000000u)

static inline uint32_t aot_add_value(
    m68k_t *cpu, uint32_t dst, uint32_t src, uint8_t sz,
    bool with_x, bool keep_z, bool upd_x
) {
    uint32_t mask = (sz == 1u) ? 0xFFu : ((sz == 2u) ? 0xFFFFu : 0xFFFFFFFFu);
    uint32_t msb = (sz == 1u) ? 0x80u : ((sz == 2u) ? 0x8000u : 0x80000000u);
    uint64_t x_in = (with_x && (cpu->sr & AOT_SR_X)) ? 1ULL : 0ULL;
    uint32_t d = dst & mask;
    uint32_t s = src & mask;
    uint64_t sum = (uint64_t)d + (uint64_t)s + x_in;
    uint32_t res = (uint32_t)(sum & mask);

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(
        AOT_SR_N | AOT_SR_V | AOT_SR_C | (upd_x ? AOT_SR_X : 0u) | (keep_z ? 0u : AOT_SR_Z)));
    if (sum > mask) {
        sr |= AOT_SR_C;
        if (upd_x) sr |= AOT_SR_X;
    }
    if (((~(d ^ s)) & (d ^ res)) & msb) sr |= AOT_SR_V;
    if (res & msb) sr |= AOT_SR_N;
    if (keep_z) {
        if (res != 0u) sr &= (uint16_t)~AOT_SR_Z;
    } else {
        if (res == 0u) sr |= AOT_SR_Z;
    }
    cpu->sr = sr;
    return res;
}

AOT_HELPER uint32_t aot_add(
    m68k_t *cpu, uint32_t dst, uint32_t src, uint8_t sz,
    bool with_x, bool keep_z, bool upd_x
) {
    return aot_add_value(cpu, dst, src, sz, with_x, keep_z, upd_x);
}

AOT_HELPER uint32_t aot_sub(
    m68k_t *cpu, uint32_t dst, uint32_t src, uint8_t sz,
    bool with_x, bool keep_z, bool upd_x
) {
    uint32_t mask = (sz == 1u) ? 0xFFu : ((sz == 2u) ? 0xFFFFu : 0xFFFFFFFFu);
    uint32_t msb = (sz == 1u) ? 0x80u : ((sz == 2u) ? 0x8000u : 0x80000000u);
    uint64_t x_in = (with_x && (cpu->sr & AOT_SR_X)) ? 1ULL : 0ULL;
    uint32_t d = dst & mask;
    uint32_t s = src & mask;
    uint64_t sub = (uint64_t)s + x_in;
    uint32_t res = (uint32_t)(((uint64_t)d - sub) & mask);

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(
        AOT_SR_N | AOT_SR_V | AOT_SR_C | (upd_x ? AOT_SR_X : 0u) | (keep_z ? 0u : AOT_SR_Z)));
    if ((uint64_t)d < sub) {
        sr |= AOT_SR_C;
        if (upd_x) sr |= AOT_SR_X;
    }
    if (((d ^ s) & (d ^ res)) & msb) sr |= AOT_SR_V;
    if (res & msb) sr |= AOT_SR_N;
    if (keep_z) {
        if (res != 0u) sr &= (uint16_t)~AOT_SR_Z;
    } else {
        if (res == 0u) sr |= AOT_SR_Z;
    }
    cpu->sr = sr;
    return res;
}

/*
 * Size-specialized ADD/SUB/CMP with 32-bit carry logic (EXP-0022). ADD and
 * SUB set X with C; CMP leaves X. ADDX/SUBX still use aot_add/aot_sub.
 */
#define AOT_ADDSUB(name, mask, msb, is_sub, upd_x)                              \
    AOT_HELPER uint32_t name(m68k_t *cpu, uint32_t dst, uint32_t src) {         \
        const uint32_t d = dst & (mask);                                        \
        const uint32_t s = src & (mask);                                        \
        const uint32_t res = ((is_sub) ? d - s : d + s) & (mask);               \
        const bool carry = (is_sub) ? (s > d) : (res < d);                      \
        const bool over = (is_sub) ? ((((d ^ s) & (d ^ res)) & (msb)) != 0u)    \
                                   : ((((~(d ^ s)) & (d ^ res)) & (msb)) != 0u);\
        uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(AOT_SR_N | AOT_SR_Z |    \
            AOT_SR_V | AOT_SR_C | ((upd_x) ? AOT_SR_X : 0u)));                  \
        if (carry) sr |= (uint16_t)(AOT_SR_C | ((upd_x) ? AOT_SR_X : 0u));      \
        if (over) sr |= AOT_SR_V;                                               \
        if ((res & (msb)) != 0u) sr |= AOT_SR_N;                                \
        if (res == 0u) sr |= AOT_SR_Z;                                          \
        cpu->sr = sr;                                                           \
        return res;                                                             \
    }
AOT_ADDSUB(aot_add_b, 0xFFu, 0x80u, false, true)
AOT_ADDSUB(aot_add_w, 0xFFFFu, 0x8000u, false, true)
AOT_ADDSUB(aot_add_l, 0xFFFFFFFFu, 0x80000000u, false, true)
AOT_ADDSUB(aot_sub_b, 0xFFu, 0x80u, true, true)
AOT_ADDSUB(aot_sub_w, 0xFFFFu, 0x8000u, true, true)
AOT_ADDSUB(aot_sub_l, 0xFFFFFFFFu, 0x80000000u, true, true)
AOT_ADDSUB(aot_cmp_res_b, 0xFFu, 0x80u, true, false)
AOT_ADDSUB(aot_cmp_res_w, 0xFFFFu, 0x8000u, true, false)
AOT_ADDSUB(aot_cmp_res_l, 0xFFFFFFFFu, 0x80000000u, true, false)
static inline void aot_cmp_b(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_cmp_res_b(c, d, s); }
static inline void aot_cmp_w(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_cmp_res_w(c, d, s); }
static inline void aot_cmp_l(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_cmp_res_l(c, d, s); }

/* The translator has already latched the address and applied the postincrement. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((__always_inline__))
#endif
static inline uint32_t aot_addq_w_mem(m68k_t *cpu, uint32_t addr, uint8_t increment, uint32_t cyc) {
    const uint32_t address = addr & 0x00FFFFFFu;
    const uint16_t offset = (uint16_t)address;
    if (address >= 0xE00000u && offset != 0xFFFFu && cpu->bus.fast_wram != NULL &&
        (address >= cpu->bus.fast_rom_size || cpu->bus.fast_rom == NULL)) {
        uint8_t *const word = cpu->bus.fast_wram + offset;
        const uint16_t value = aot_be_r16(word);
        const uint16_t sum = (uint16_t)aot_add_value(cpu, value, increment, 2u,
                                                    false, false, true);
        aot_be_w16(word, sum);
        return cyc;
    }

    /* Preserve the bus access order and the existing wrapped-word behavior. */
    const uint16_t value = aot_r16(cpu, addr, cyc);
    const uint16_t sum = (uint16_t)aot_add_w(cpu, value, increment);
    return aot_w16(cpu, addr, sum, cyc);
}

/*
 * A write to SR in transfer-timing code (EXP-0071): as the interpreter's
 * set_sr and sr_written in m68k.c. The valid bits only; a change of the S
 * bit swaps the stack pointers; with interrupts sampled at runs only, an
 * interrupt check is raised (IRQ_EVENT_CHECK, 1 in m68k.c) unless one is
 * already waiting or no interrupt is ready under the new mask (EXP-0076:
 * the check, served at this test point, would take nothing; the level
 * changes in a run only with a check of its own). The caller ends the
 * block at this test point.
 */
AOT_HELPER void aot_sr_write(m68k_t *cpu, uint16_t new_sr, uint32_t cyc) {
    new_sr &= 0xA71Fu;
    if (((cpu->sr ^ new_sr) & AOT_SR_S) != 0u) {
        if ((cpu->sr & AOT_SR_S) != 0u) {
            cpu->ssp = cpu->a[7];
            cpu->a[7] = cpu->usp;
        } else {
            cpu->usp = cpu->a[7];
            cpu->a[7] = cpu->ssp;
        }
    }
    cpu->sr = new_sr;
    const uint8_t level = cpu->irq_level;
    if (cpu->irq_on_run_only && cpu->irq_event == 0u && level != 0u &&
        (level == 7u || level > ((new_sr >> 8) & 7u))) {
        cpu->irq_event = 1u;
        cpu->irq_event_at = cpu->cycles + cyc;
    }
}

/* ABCD / SBCD (EXP-0069): as the interpreter's bcd_add and bcd_sub in m68k.c. */
AOT_HELPER uint8_t aot_bcd_add(m68k_t *cpu, uint8_t dst, uint8_t src) {
    int x = (cpu->sr & AOT_SR_X) ? 1 : 0;
    int lo = (int)(dst & 0x0Fu) + (int)(src & 0x0Fu) + x;
    int hi = (int)(dst & 0xF0u) + (int)(src & 0xF0u);
    int res = hi + lo;
    if (lo > 9) res += 6;
    bool c = false;
    if (res > 0x99) {
        res += 0x60;
        c = true;
    }
    uint8_t out = (uint8_t)(res & 0xFF);
    cpu->sr &= (uint16_t)~(AOT_SR_X | AOT_SR_C | AOT_SR_V | AOT_SR_N);
    if (c) cpu->sr |= (AOT_SR_X | AOT_SR_C);
    if (out != 0u) cpu->sr &= (uint16_t)~AOT_SR_Z;
    if (out & 0x80u) cpu->sr |= AOT_SR_N;
    return out;
}

AOT_HELPER uint8_t aot_bcd_sub(m68k_t *cpu, uint8_t dst, uint8_t src) {
    int x = (cpu->sr & AOT_SR_X) ? 1 : 0;
    int lo = (int)(dst & 0x0Fu) - (int)(src & 0x0Fu) - x;
    int hi = (int)(dst & 0xF0u) - (int)(src & 0xF0u);
    int res = hi + lo;
    if (lo < 0) res -= 6;
    bool c = false;
    if (res < 0) {
        res -= 0x60;
        c = true;
    }
    uint8_t out = (uint8_t)(res & 0xFF);
    cpu->sr &= (uint16_t)~(AOT_SR_X | AOT_SR_C | AOT_SR_V | AOT_SR_N);
    if (c) cpu->sr |= (AOT_SR_X | AOT_SR_C);
    if (out != 0u) cpu->sr &= (uint16_t)~AOT_SR_Z;
    if (out & 0x80u) cpu->sr |= AOT_SR_N;
    return out;
}

AOT_HELPER bool aot_cond(uint16_t sr, uint8_t cc) {
    bool c = (sr & AOT_SR_C) != 0u;
    bool v = (sr & AOT_SR_V) != 0u;
    bool z = (sr & AOT_SR_Z) != 0u;
    bool n = (sr & AOT_SR_N) != 0u;
    switch (cc & 0x0Fu) {
    case 0: return true;
    case 1: return false;
    case 2: return !c && !z;
    case 3: return c || z;
    case 4: return !c;
    case 5: return c;
    case 6: return !z;
    case 7: return z;
    case 8: return !v;
    case 9: return v;
    case 10: return !n;
    case 11: return n;
    case 12: return n == v;
    case 13: return n != v;
    case 14: return !z && (n == v);
    default: return z || (n != v);
    }
}

AOT_HELPER uint32_t aot_idx(const m68k_t *cpu, uint16_t ext) {
    uint8_t xreg = (uint8_t)((ext >> 12) & 7u);
    uint32_t xval = (ext & 0x8000u) ? cpu->a[xreg] : cpu->d[xreg];
    if ((ext & 0x0800u) == 0u) {
        xval = (uint32_t)(int32_t)(int16_t)(xval & 0xFFFFu);
    }
    int32_t disp = (int32_t)(int8_t)(ext & 0xFFu);
    return (uint32_t)disp + xval;
}

/*
 * Powers of two by exponent. The SH-2 shifts only by fixed amounts, so a
 * shift by a variable count is a library call there; a multiply by 2^n is
 * one or two instructions (EXP-0025).
 */
static const uint32_t aot_pow2[32] = {
    0x00000001u, 0x00000002u, 0x00000004u, 0x00000008u,
    0x00000010u, 0x00000020u, 0x00000040u, 0x00000080u,
    0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u,
    0x00001000u, 0x00002000u, 0x00004000u, 0x00008000u,
    0x00010000u, 0x00020000u, 0x00040000u, 0x00080000u,
    0x00100000u, 0x00200000u, 0x00400000u, 0x00800000u,
    0x01000000u, 0x02000000u, 0x04000000u, 0x08000000u,
    0x10000000u, 0x20000000u, 0x40000000u, 0x80000000u,
};

/*
 * Closed-form LSL/LSR/ASL/ASR for one size (EXP-0023): result, then C and X
 * from the last bit shifted out, V for ASL when the sign changed during the
 * shift. A zero count clears C and keeps X. Logical shifts multiply by a
 * power of two: the product holds the result and, next to it, the last bit
 * shifted out (EXP-0025). Always inline: the translator calls it directly
 * for an immediate count, which folds to a fixed shift.
 */
AOT_INLINE uint32_t aot_shift_fast(
    m68k_t *cpu, bool arith, bool left, uint32_t bits, uint32_t val, uint32_t n
) {
    const uint32_t mask = (bits == 32u) ? 0xFFFFFFFFu : ((1u << bits) - 1u);
    const uint32_t msb = 1u << (bits - 1u);
    val &= mask;
    uint32_t res;
    bool c = false;
    bool v = false;
    if (n == 0u) {
        res = val;
    } else if (!arith && bits != 32u) {
        /* val < 2^16: a 32-bit product holds val << n or val << (16 - n). */
        if (n > 16u) {
            res = 0u;
        } else if (left) {
            const uint32_t p = val * aot_pow2[n];
            res = p & mask;
            c = (p & (mask + 1u)) != 0u;
        } else {
            const uint32_t p = val * aot_pow2[16u - n];
            res = p >> 16;
            c = (p & 0x8000u) != 0u;
        }
    } else if (!arith) {
        if (n > 32u) {
            res = 0u;
        } else if (left) {
            if (n == 32u) {
                res = 0u;
                c = (val & 1u) != 0u;
            } else {
                const uint64_t p = (uint64_t)val * aot_pow2[n];
                res = (uint32_t)p;
                c = ((uint32_t)(p >> 32) & 1u) != 0u;
            }
        } else {
            const uint64_t p = (uint64_t)val * aot_pow2[32u - n];
            res = (uint32_t)(p >> 32);
            c = ((uint32_t)p & 0x80000000u) != 0u;
        }
    } else if (left) {
        if (n < bits) {
            res = (val << n) & mask;
            c = ((val >> (bits - n)) & 1u) != 0u;
            if (arith) {
                /* The top n+1 bits must all match for the sign to stay put. */
                const uint32_t top = val >> (bits - n - 1u);
                const uint32_t all = (n + 1u == 32u) ? 0xFFFFFFFFu : ((1u << (n + 1u)) - 1u);
                v = top != 0u && top != all;
            }
        } else {
            res = 0u;
            c = (n == bits) && ((val & 1u) != 0u);
            v = arith && val != 0u;
        }
    } else if (!arith) {
        if (n < bits) {
            res = val >> n;
            c = ((val >> (n - 1u)) & 1u) != 0u;
        } else {
            res = 0u;
            c = (n == bits) && ((val & msb) != 0u);
        }
    } else {
        const bool neg = (val & msb) != 0u;
        if (n < bits) {
            res = (val >> n) | (neg ? (mask & ~(mask >> n)) : 0u);
            c = ((val >> (n - 1u)) & 1u) != 0u;
        } else {
            res = neg ? mask : 0u;
            c = neg;
        }
    }
    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(AOT_SR_N | AOT_SR_Z | AOT_SR_V | AOT_SR_C));
    if (n != 0u) {
        sr = (uint16_t)((sr & (uint16_t)~AOT_SR_X) | (c ? (AOT_SR_X | AOT_SR_C) : 0u));
    }
    if (v) sr |= AOT_SR_V;
    if ((res & msb) != 0u) sr |= AOT_SR_N;
    if (res == 0u) sr |= AOT_SR_Z;
    cpu->sr = sr;
    return res;
}

#define AOT_SHIFT_FN(name, arith, left, bits)                                   \
    AOT_HELPER uint32_t name(m68k_t *cpu, uint32_t val, uint32_t n) {           \
        return aot_shift_fast(cpu, arith, left, bits, val, n);                  \
    }
AOT_SHIFT_FN(aot_lsl_b, false, true, 8u)
AOT_SHIFT_FN(aot_lsl_w, false, true, 16u)
AOT_SHIFT_FN(aot_lsl_l, false, true, 32u)
AOT_SHIFT_FN(aot_lsr_b, false, false, 8u)
AOT_SHIFT_FN(aot_lsr_w, false, false, 16u)
AOT_SHIFT_FN(aot_lsr_l, false, false, 32u)
AOT_SHIFT_FN(aot_asl_b, true, true, 8u)
AOT_SHIFT_FN(aot_asl_w, true, true, 16u)
AOT_SHIFT_FN(aot_asl_l, true, true, 32u)
AOT_SHIFT_FN(aot_asr_b, true, false, 8u)
AOT_SHIFT_FN(aot_asr_w, true, false, 16u)
AOT_SHIFT_FN(aot_asr_l, true, false, 32u)

AOT_HELPER uint32_t aot_shift(
    m68k_t *cpu, uint8_t type, bool left, uint8_t sz, uint32_t val, uint32_t count
) {
    uint32_t mask = (sz == 1u) ? 0xFFu : ((sz == 2u) ? 0xFFFFu : 0xFFFFFFFFu);
    uint32_t msb = (sz == 1u) ? 0x80u : ((sz == 2u) ? 0x8000u : 0x80000000u);
    val &= mask;
    bool x_flag = (cpu->sr & AOT_SR_X) != 0u;
    bool c_flag = (type == 2u && count == 0u) ? x_flag : false;
    bool v_flag = false;
    bool update_x = (type != 3u);

    for (uint32_t i = 0u; i < count; i++) {
        switch (type) {
        case 0u:
            if (left) {
                bool out = (val & msb) != 0u;
                val = (val << 1) & mask;
                if (((val & msb) != 0u) != out) v_flag = true;
                c_flag = out;
            } else {
                c_flag = (val & 1u) != 0u;
                val = (val >> 1) | (val & msb);
            }
            x_flag = c_flag;
            break;
        case 1u:
            if (left) {
                c_flag = (val & msb) != 0u;
                val = (val << 1) & mask;
            } else {
                c_flag = (val & 1u) != 0u;
                val = val >> 1;
            }
            x_flag = c_flag;
            break;
        case 2u:
            if (left) {
                bool out = (val & msb) != 0u;
                val = ((val << 1) & mask) | (x_flag ? 1u : 0u);
                x_flag = out;
                c_flag = out;
            } else {
                bool out = (val & 1u) != 0u;
                val = (val >> 1) | (x_flag ? msb : 0u);
                x_flag = out;
                c_flag = out;
            }
            break;
        default:
            if (left) {
                c_flag = (val & msb) != 0u;
                val = ((val << 1) & mask) | (c_flag ? 1u : 0u);
            } else {
                c_flag = (val & 1u) != 0u;
                val = (val >> 1) | (c_flag ? msb : 0u);
            }
            break;
        }
    }

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(
        AOT_SR_N | AOT_SR_Z | AOT_SR_V | AOT_SR_C | (update_x ? AOT_SR_X : 0u)));
    if (val & msb) sr |= AOT_SR_N;
    if (val == 0u) sr |= AOT_SR_Z;
    if (v_flag) sr |= AOT_SR_V;
    if (c_flag) sr |= AOT_SR_C;
    if (update_x && x_flag) sr |= AOT_SR_X;
    cpu->sr = sr;
    return val;
}

AOT_HELPER uint32_t aot_movem_store(
    m68k_t *cpu, uint16_t mask, uint8_t ea_mode, uint8_t ea_reg,
    uint32_t base_addr, bool is_long, uint32_t cyc
) {
    uint32_t step = is_long ? 4u : 2u;
    if (ea_mode == 4u) {
        uint32_t orig_an = cpu->a[ea_reg];
        uint32_t addr = orig_an;
        for (uint32_t i = 0u; i < 16u; i++) {
            if ((mask & (1u << i)) == 0u) continue;
            uint32_t r = 15u - i;
            addr -= step;
            uint32_t val = (r < 8u) ? cpu->d[r] : ((r - 8u == ea_reg) ? orig_an : cpu->a[r - 8u]);
            if (is_long) cyc = aot_w32(cpu, addr, val, cyc);
            else cyc = aot_w16(cpu, addr, (uint16_t)(val & 0xFFFFu), cyc);
        }
        cpu->a[ea_reg] = addr;
    } else {
        uint32_t addr = base_addr;
        for (uint32_t i = 0u; i < 16u; i++) {
            if ((mask & (1u << i)) == 0u) continue;
            uint32_t val = (i < 8u) ? cpu->d[i] : cpu->a[i - 8u];
            if (is_long) cyc = aot_w32(cpu, addr, val, cyc);
            else cyc = aot_w16(cpu, addr, (uint16_t)(val & 0xFFFFu), cyc);
            addr += step;
        }
    }
    return cyc;
}

AOT_HELPER void aot_movem_load(
    m68k_t *cpu, uint16_t mask, uint8_t ea_mode, uint8_t ea_reg,
    uint32_t base_addr, bool is_long, uint32_t cyc
) {
    uint32_t step = is_long ? 4u : 2u;
    uint32_t addr = base_addr;
    for (uint32_t i = 0u; i < 16u; i++) {
        if ((mask & (1u << i)) == 0u) continue;
        uint32_t val = is_long
            ? aot_r32(cpu, addr, cyc)
            : (uint32_t)(int32_t)(int16_t)aot_r16(cpu, addr, cyc);
        addr += step;
        if (i < 8u) cpu->d[i] = val;
        else cpu->a[i - 8u] = val;
    }
    if (ea_mode == 3u && (mask & (1u << (8u + ea_reg))) == 0u) {
        cpu->a[ea_reg] = addr;
    }
}

/* MULU: 38 + 2n, n = set source bits. MULS: n = 01/10 transitions of source:0. */
static inline uint32_t aot_mul_time(uint16_t src, bool is_signed) {
    uint32_t v = is_signed ? ((((uint32_t)src << 1) ^ (uint32_t)src) & 0xFFFFu) : src;
    uint32_t n = 0u;
    while (v != 0u) {
        v &= v - 1u;
        n++;
    }
    return 38u + 2u * n;
}

static inline uint32_t aot_divu_time(uint32_t dividend, uint16_t divisor) {
    if ((dividend >> 16) >= divisor) return 10u;
    uint32_t hdivisor = (uint32_t)divisor << 16;
    uint32_t mcycles = 38u;
    for (int i = 0; i < 15; i++) {
        uint32_t temp = dividend;
        dividend <<= 1;
        if ((temp & 0x80000000u) != 0u) {
            dividend -= hdivisor;
        } else {
            mcycles += 2u;
            if (dividend >= hdivisor) {
                dividend -= hdivisor;
                mcycles--;
            }
        }
    }
    return mcycles * 2u;
}

static inline uint32_t aot_divs_time(int32_t dividend, int16_t divisor) {
    uint32_t mcycles = 6u;
    if (dividend < 0) mcycles++;
    uint32_t adividend = (dividend < 0) ? (uint32_t)0u - (uint32_t)dividend : (uint32_t)dividend;
    uint32_t adivisor = (divisor < 0) ? (uint32_t)(-(int32_t)divisor) : (uint32_t)divisor;
    if ((adividend >> 16) >= adivisor) return (mcycles + 2u) * 2u;
    uint32_t aquot = adividend / adivisor;
    mcycles += 55u;
    if (divisor >= 0) {
        if (dividend >= 0) mcycles--;
        else mcycles++;
    }
    for (int i = 0; i < 15; i++) {
        if ((aquot & 0x8000u) == 0u) mcycles++;
        aquot <<= 1;
    }
    return mcycles * 2u;
}

AOT_HELPER uint32_t aot_divu(
    m68k_t *cpu, uint32_t dn, uint16_t divisor, uint32_t *out_div_cyc
) {
    uint32_t dividend = cpu->d[dn];
    *out_div_cyc = aot_divu_time(dividend, divisor);
    uint32_t q = dividend / divisor;
    uint32_t r = dividend % divisor;
    if (q > 0xFFFFu) {
        cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~AOT_SR_C) | AOT_SR_V);
        return 0u;
    }
    cpu->d[dn] = ((r & 0xFFFFu) << 16) | (q & 0xFFFFu);
    aot_nz_w(cpu, q);
    return 1u;
}

AOT_HELPER void aot_divs(
    m68k_t *cpu, uint32_t dn, int16_t divisor, uint32_t *out_div_cyc
) {
    int32_t dividend = (int32_t)cpu->d[dn];
    *out_div_cyc = aot_divs_time(dividend, divisor);
    if (dividend == INT32_MIN && divisor == -1) {
        cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~AOT_SR_C) | AOT_SR_V);
        return;
    }
    int32_t q = dividend / divisor;
    int32_t r = dividend % divisor;
    if (q < -32768 || q > 32767) {
        cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~AOT_SR_C) | AOT_SR_V);
        return;
    }
    uint16_t q16 = (uint16_t)(int16_t)q;
    uint16_t r16 = (uint16_t)(int16_t)r;
    cpu->d[dn] = ((uint32_t)r16 << 16) | q16;
    aot_nz_w(cpu, q16);
}

#if AOT_TIMING == 0
/*
 * Cycles from block entry until the next bus refresh delay, or UINT32_MAX when
 * refresh is disabled. Blocks keep this window in a local `rdl`.
 */
AOT_HELPER uint32_t aot_refresh_window(const m68k_t *cpu) {
    if (cpu->refresh_period == 0u) return UINT32_MAX;
    if (cpu->refresh_at <= cpu->cycles) return 0u;
    return (uint32_t)(cpu->refresh_at - cpu->cycles);
}
#endif /* AOT_TIMING == 0 */

#ifdef MDRT_TRACE_HOOK
/* Debug builds only: report each translated instruction start (EXP-0019). */
static inline void aot_trace(m68k_t *cpu, uint32_t pc, uint32_t cyc) {
#if AOT_TIMING != 0
    /* The interpreter settles the bulk delay before every instruction. */
    cpu->cycles += m68k_bulk_settle(cpu, cpu->cycles + cyc);
#endif
    uint32_t saved_pc = cpu->pc;
    cpu->pc = pc;
    cpu->io_cycles = cyc;
    mdrt_trace_insn(cpu);
    cpu->io_cycles = 0u;
    cpu->pc = saved_pc;
}
#define AOT_TRACE(pc) aot_trace(cpu, (pc), cyc)
#else
#define AOT_TRACE(pc) ((void)0)
#endif

#if AOT_TIMING == 0
/* Charge the 2-cycle refresh delay at an instruction fetch (see m68k_step). */
#define AOT_REFRESH()                              \
    do {                                           \
        if (cyc >= rdl) {                          \
            rdl = cyc + cpu->refresh_period;       \
            cyc += 2u;                             \
        }                                          \
    } while (0)

/* Fixed instruction path shorter than one refresh interval. The table
 * maps a due phase to the instruction fetch that first reaches it. */
#define AOT_PATH(table, last, cost)                         \
    do {                                                    \
        if (cyc + (last) >= rdl) {                          \
            uint32_t phase = rdl > cyc ? rdl - cyc : 0u;   \
            rdl = cyc + (table)[phase] + 128u;              \
            cyc += 2u;                                      \
        }                                                   \
        cyc += (cost);                                      \
    } while (0)

/*
 * Cold path of the per-instruction check (cyc >= lim, lim = min(budget,
 * rdl)) once the budget check has passed: charge a due refresh, then
 * recompute lim.
 */
#define AOT_REFRESH_SLOW()                         \
    do {                                           \
        AOT_REFRESH();                             \
        lim = (rdl < budget) ? rdl : budget;       \
    } while (0)

/*
 * Charge the refresh delays due at the n instruction starts cyc + offs[k]
 * of a block whose instructions before the last do not read the time, as
 * AOT_REFRESH would at each start (EXP-0023). Returns (rdl << 32) | delay.
 */
AOT_HELPER uint64_t aot_refresh_block(
    const m68k_t *cpu, uint32_t cyc, uint32_t rdl, const uint16_t *offs, uint32_t n
) {
    uint32_t extra = 0u;
    for (uint32_t k = 0; k < n; k++) {
        uint32_t at = cyc + offs[k] + extra;
        if (at >= rdl) {
            rdl = at + cpu->refresh_period;
            extra += 2u;
        }
    }
    return ((uint64_t)rdl << 32) | extra;
}

#define AOT_REFRESH_BLOCK(offs, n)                                  \
    do {                                                            \
        uint64_t aot_rb = aot_refresh_block(cpu, cyc, rdl, (offs), (n)); \
        rdl = (uint32_t)(aot_rb >> 32);                             \
        cyc += (uint32_t)aot_rb;                                    \
        lim = (rdl < budget) ? rdl : budget;                        \
    } while (0)

/* Let one refresh pass when the variable part of a long instruction reaches it. */
#define AOT_REFRESH_SKIP(var_cyc)                  \
    do {                                           \
        if (cyc + (var_cyc) >= rdl) {              \
            rdl += cpu->refresh_period;            \
            lim = (rdl < budget) ? rdl : budget;   \
        }                                          \
    } while (0)

AOT_HELPER uint32_t aot_finish(
    m68k_t *cpu, uint32_t exit_pc, uint32_t cyc, uint32_t insns, uint32_t rdl
) {
    cpu->pc = exit_pc;
    if (cpu->refresh_period != 0u) {
        cpu->refresh_at = cpu->cycles + rdl;
        if (cpu->io_refresh_shift != 0u) {
            /* A DMA halt ended between cycles (see m68k_halt_until). */
            m68k_refresh_shift(cpu, &cpu->refresh_at, cpu->io_refresh_shift);
            cpu->io_refresh_shift = 0u;
        }
    }
    cpu->cycles += cyc;
    cpu->instructions += insns;
    return cyc;
}
#else
/*
 * Bulk timing: settle the delay owed up to the block's end, then fold in the
 * block's time. A DMA halt that ended between cycles moves no refresh
 * deadline here; it only ended the block.
 */
AOT_HELPER uint32_t aot_finish(m68k_t *cpu, uint32_t exit_pc, uint32_t cyc, uint32_t insns) {
    cpu->pc = exit_pc;
    cpu->io_refresh_shift = 0u;
#if AOT_TIMING == 2 && defined(MDRT_IRQ_LOST)
    cpu->aot_insn_index = 0u; /* the interpreter's bus requests see none */
#endif
    cpu->cycles += m68k_bulk_settle(cpu, cpu->cycles + cyc);
    cpu->cycles += cyc;
    cpu->instructions += insns;
    return cyc;
}
#endif /* AOT_TIMING */

/*
 * A BSR or JSR to a native routine (EXP-0047; the translator's --natives).
 * The interpreter's hook (native_call in m68k.c) runs inside the call
 * instruction; translated code calls the routine directly and charges the
 * same: the call's cycles, the routine's, the bus time it moved forward
 * (io_cycles), 16 for the RTS and, in exact timing, 2 for each bus refresh
 * due inside that time (m68k_native_refresh, which also counts them in
 * delay_cycles_total). No push, no jump.
 *
 * The CPU is made current first, as the interpreter has it at that point:
 * PC after the call, the time at the call's start in cycles (io_cycles 0),
 * the instructions before it, the refresh deadline (exact) or the bulk
 * delay settled to the call's start (relaxed timing). So a routine that
 * runs 68000 code on the interpreter (m68k_call) sees the state it would
 * under the interpreter. Afterwards the block takes its time, count and
 * deadline back from the CPU; delay a relaxed-timing routine settled
 * itself stays in cycles, as aot_bulk_settle leaves it. A fault, an
 * interrupt request or anything else aot_io_break reports ends the block
 * before its next instruction (exact, bulk) or at the test point after
 * the call (transfer), where the run loop serves it as the interpreter
 * does after the call. After a fault the call counts no time and no
 * instruction, and PC stays where the routine left it, as in the
 * interpreter (AOT_NATIVE_FAULT_EXIT).
 *
 * The translator emits AOT_NATIVE_CALL for a BSR or JSR whose static
 * target is listed and, behind a perfect-hash test of the run-time target
 * (AOT_NAT_SLOT, aot_nat_slots in the generated file), for a JSR through a
 * register or table, so every call the interpreter's hook would take is
 * taken.
 */
/* What aot_native_call reports: ran, handed back at entry, handed off part way. */
enum { AOT_NATIVE_RAN = 0u, AOT_NATIVE_DECLINED = 1u, AOT_NATIVE_HANDED_OFF = 2u };

AOT_HELPER uint32_t aot_native_call(m68k_t *cpu, m68k_native_fn fn, uint32_t call_cyc,
                                    uint32_t target) {
#if AOT_TIMING == 2 && defined(MDRT_IRQ_LOST)
    cpu->aot_insn_index = 0u; /* the interpreter's bus requests see none */
#endif
    cpu->native_calls_total++;
    cpu->native_call_cyc = call_cyc; /* EXP-0100: nat_body_budget */
    /*
     * As exec_one around the call: io_cycles holds the bus time the routine
     * moves forward (nat_spend, wait states, halts), charged after it with
     * the routine's own time, and both start at 0.
     */
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    /* The routine may hand itself back before it changes anything (nat_decline). */
    cpu->native_decline_pc = target & 0x00FFFFFFu;
    cpu->native_declined = false;
    cpu->native_handoff_pc = 0u;
    const uint32_t outer = cpu->native_active;
    cpu->native_active = target & 0x00FFFFFFu;
    cpu->native_halts_seen = cpu->halts_total;
    MDRT_PROF_BEGIN(prof_native);
    const uint32_t body = fn(cpu);
    MDRT_PROF_NATIVE_END(prof_native, cpu, fn);
    cpu->native_active = outer;
    cpu->native_decline_pc = 0u;
    /* Handed off part way (EXP-0060): the RTS is the 68000 code's to run. */
    const bool handed_off = !cpu->faulted && cpu->native_handoff_pc != 0u;
#if AOT_TIMING == 2
    cpu->between_test_points = false; /* the call is a test point */
#endif
    if (cpu->native_declined) {
        /*
         * Handed back (EXP-0050): the call instruction as the 68000 makes
         * it, as the interpreter's hook does. Its time here, with a bus
         * refresh due at its start; the caller pushes the return address
         * and leaves the block for the routine's entry (AOT_NATIVE_CALL).
         */
        cpu->native_declined = false;
        cpu->native_calls_total--;
        cpu->native_declines_total++;
#if AOT_TIMING == 0
        if (cpu->refresh_period != 0u && cpu->cycles >= cpu->refresh_at) {
            cpu->refresh_at = cpu->cycles + cpu->refresh_period;
            cpu->cycles += 2u;
        }
#endif
        cpu->cycles += call_cyc;
        return AOT_NATIVE_DECLINED;
    }
    const uint32_t total = call_cyc + body + (handed_off ? 0u : 16u);
#if AOT_TIMING == 0
    m68k_native_refresh(cpu, total, true);
#endif
    if (!cpu->faulted) {
        cpu->cycles += cpu->io_cycles + total;
    }
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    return handed_off ? AOT_NATIVE_HANDED_OFF : AOT_NATIVE_RAN;
}

/*
 * A resume point (EXP-0100): translated code reaching the block at `pc`
 * calls fn, which may run the rest of a native routine that handed itself
 * to the 68000 code there (nat_rest), from the registers as they are. It
 * returns its cycles and sets cpu->pc (where it stopped, or the address
 * its RTS returned to), or hands back (nat_decline with `pc`) without
 * changing anything, and the block runs as translated. Returns 1 when it
 * ran.
 */
AOT_HELPER uint32_t aot_native_resume(m68k_t *cpu, m68k_native_fn fn, uint32_t pc) {
#if AOT_TIMING == 2 && defined(MDRT_IRQ_LOST)
    cpu->aot_insn_index = 0u;
#endif
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    cpu->native_decline_pc = pc & 0x00FFFFFFu;
    cpu->native_declined = false;
    cpu->native_handoff_pc = 0u;
    cpu->native_call_cyc = 0u;
    const uint32_t outer = cpu->native_active;
    cpu->native_active = pc & 0x00FFFFFFu;
    cpu->native_halts_seen = cpu->halts_total;
    const uint32_t body = fn(cpu);
    cpu->native_active = outer;
    cpu->native_decline_pc = 0u;
    if (cpu->native_declined) {
        cpu->native_declined = false;
        return 0u;
    }
#if AOT_TIMING == 2
    cpu->between_test_points = false; /* it ends at an instruction boundary */
#endif
    /* Not a native call: the interpreter runs the same as 68000 code, and the
     * routine counts those instructions in cpu->instructions itself. */
#if AOT_TIMING == 0
    m68k_native_refresh(cpu, body, true);
#endif
    if (!cpu->faulted) {
        cpu->cycles += cpu->io_cycles + body;
    }
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    return 1u;
}

/*
 * After a routine handed itself back (aot_native_call returned true): push
 * the return address at the call instruction's start time and leave the
 * block for the routine's entry, where the dispatcher runs the 68000 routine
 * as ordinary code (translated, EXP-0069, or interpreted) with a real return address
 * (it may drop it, wait for an interrupt, or return through its RTS). The
 * call instruction is counted here, with the instructions of its run
 * before it.
 */
#define AOT_NATIVE_HAND_BACK(call_cyc, run_idx, next_pc, target)                 \
    do {                                                                        \
        cpu->a[7] -= 4u;                                                        \
        cyc = aot_w32(cpu, cpu->a[7], (next_pc), cyc - (call_cyc)) + (call_cyc); \
        insns += (run_idx) + 1u;                                                \
        exit_pc = (target) & 0x00FFFFFFu;                                       \
        goto out;                                                               \
    } while (0)

/*
 * After a routine handed the rest of itself off (EXP-0060; aot_native_call
 * returned AOT_NATIVE_HANDED_OFF, its time charged): write the return
 * address into its slot, below A7 at the call (sp0), and leave the block for
 * the point it named, where the 68000 code goes on as ordinary code. The
 * call instruction is counted, with the instructions of its run before it.
 */
#define AOT_NATIVE_HAND_OFF(run_idx, next_pc, sp0)                              \
    do {                                                                        \
        cyc = aot_w32(cpu, (sp0) - 4u, (next_pc), cyc);                         \
        insns += (run_idx) + 1u;                                                \
        exit_pc = cpu->native_handoff_pc;                                       \
        cpu->native_handoff_pc = 0u;                                            \
        cpu->native_handoffs_total++;                                           \
        goto out;                                                               \
    } while (0)

/*
 * After a native routine faulted: leave the block at once with PC where
 * the routine left it (where a 68000 subroutine it ran stopped, or after the
 * call), as the interpreter does. The call is not counted; the instructions
 * of its run before it are (a run counts them only after its last one).
 */
#define AOT_NATIVE_FAULT_EXIT(run_idx)                                          \
    do {                                                                        \
        if (cpu->faulted) {                                                     \
            insns += (run_idx);                                                 \
            exit_pc = cpu->pc;                                                  \
            goto out;                                                           \
        }                                                                       \
    } while (0)

#if AOT_TIMING == 0
#define AOT_NATIVE_CALL(fn, call_cyc, run_idx, next_pc, target)                         \
    do {                                                                        \
        const uint64_t aot_nc = cpu->cycles;                                    \
        const uint64_t aot_ni = cpu->instructions;                              \
        cpu->pc = (next_pc);                                                    \
        cpu->cycles = aot_nc + cyc;                                             \
        cpu->instructions = aot_ni + insns + (run_idx);                         \
        if (cpu->refresh_period != 0u) cpu->refresh_at = aot_nc + rdl;          \
        const uint32_t aot_sp0 = cpu->a[7];                                     \
        const uint32_t aot_nh = aot_native_call(cpu, (fn), (call_cyc), (target)); \
        cyc = (uint32_t)(cpu->cycles - aot_nc);                                 \
        insns = (uint32_t)(cpu->instructions - aot_ni) - (run_idx);             \
        if (cpu->refresh_period != 0u) rdl = (uint32_t)(cpu->refresh_at - aot_nc); \
        cpu->cycles = aot_nc;                                                   \
        cpu->instructions = aot_ni;                                             \
        lim = (rdl < budget) ? rdl : budget;                                    \
        if (AOT_UNLIKELY(aot_nh == AOT_NATIVE_DECLINED))                        \
            AOT_NATIVE_HAND_BACK(call_cyc, run_idx, next_pc, target);           \
        if (AOT_UNLIKELY(aot_nh == AOT_NATIVE_HANDED_OFF))                      \
            AOT_NATIVE_HAND_OFF(run_idx, next_pc, aot_sp0);                     \
        if (AOT_UNLIKELY(cpu->faulted || aot_io_break(cpu))) {                  \
            AOT_NATIVE_FAULT_EXIT(run_idx);                                     \
            budget = 0u;                                                        \
            lim = 0u;                                                           \
        }                                                                       \
    } while (0)
#else
#define AOT_NATIVE_CALL(fn, call_cyc, run_idx, next_pc, target)                         \
    do {                                                                        \
        cpu->cycles += m68k_bulk_settle(cpu, cpu->cycles + cyc);                \
        const uint64_t aot_nc = cpu->cycles;                                    \
        const uint64_t aot_ni = cpu->instructions;                              \
        const uint64_t aot_nd = cpu->delay_cycles_total;                        \
        cpu->pc = (next_pc);                                                    \
        cpu->cycles = aot_nc + cyc;                                             \
        cpu->instructions = aot_ni + insns + (run_idx);                         \
        const uint32_t aot_sp0 = cpu->a[7];                                     \
        const uint32_t aot_nh = aot_native_call(cpu, (fn), (call_cyc), (target)); \
        const uint32_t aot_nds = (uint32_t)(cpu->delay_cycles_total - aot_nd);  \
        cyc = (uint32_t)(cpu->cycles - aot_nc) - aot_nds;                       \
        insns = (uint32_t)(cpu->instructions - aot_ni) - (run_idx);             \
        cpu->cycles = aot_nc + aot_nds;                                         \
        cpu->instructions = aot_ni;                                             \
        if (AOT_UNLIKELY(aot_nh == AOT_NATIVE_DECLINED))                        \
            AOT_NATIVE_HAND_BACK(call_cyc, run_idx, next_pc, target);           \
        if (AOT_UNLIKELY(aot_nh == AOT_NATIVE_HANDED_OFF))                      \
            AOT_NATIVE_HAND_OFF(run_idx, next_pc, aot_sp0);                     \
        if (AOT_UNLIKELY(cpu->faulted || aot_io_break(cpu))) {                  \
            AOT_NATIVE_FAULT_EXIT(run_idx);                                     \
            budget = 0u;                                                        \
        }                                                                       \
    } while (0)
#endif

/*
 * At a resume point's block (EXP-0100): see aot_native_resume. Exact timing
 * leaves the block to the 68000 code: a native routine charges its bus
 * refreshes in one sum after it (m68k_native_refresh), a few cycles off the
 * 68000's, which the interpreter, running the same block as 68000 code,
 * would not match. The relaxed modes charge them in bulk either way.
 */
#if AOT_TIMING == 0
#define AOT_NATIVE_RESUME(fn, pc_) ((void)(fn))
#else
#define AOT_NATIVE_RESUME(fn, pc_)                                              \
    do {                                                                        \
        cpu->cycles += m68k_bulk_settle(cpu, cpu->cycles + cyc);                \
        const uint64_t aot_nc = cpu->cycles;                                    \
        const uint64_t aot_ni = cpu->instructions;                              \
        const uint64_t aot_nd = cpu->delay_cycles_total;                        \
        cpu->pc = (pc_);                                                        \
        cpu->cycles = aot_nc + cyc;                                             \
        cpu->instructions = aot_ni + insns;                                     \
        const uint32_t aot_nr = aot_native_resume(cpu, (fn), (pc_));            \
        const uint32_t aot_nds = (uint32_t)(cpu->delay_cycles_total - aot_nd);  \
        cyc = (uint32_t)(cpu->cycles - aot_nc) - aot_nds;                       \
        insns = (uint32_t)(cpu->instructions - aot_ni);                         \
        cpu->cycles = aot_nc + aot_nds;                                         \
        cpu->instructions = aot_ni;                                             \
        if (aot_nr != 0u) {                                                     \
            exit_pc = cpu->pc;                                                  \
            goto out;                                                           \
        }                                                                       \
    } while (0)
#endif

#endif /* MDRT_M68K_AOT_H */
