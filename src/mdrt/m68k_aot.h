#ifndef MDRT_M68K_AOT_H
#define MDRT_M68K_AOT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "m68k.h"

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
#else
#define AOT_HELPER static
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

/*
 * Memory helpers take the block's elapsed cycles. Only the MMIO path uses
 * them: it publishes the instruction start time in io_cycles for the bus.
 * Writes return the elapsed cycles, which a DMA halt may have advanced.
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
    cpu->io_cycles = cyc;
    uint8_t v = cpu->bus.read8(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    return v;
}

AOT_HELPER uint16_t aot_r16(m68k_t *cpu, uint32_t addr, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    uint16_t fv;
    if (aot_r16_fast(cpu, a, &fv)) {
        return fv;
    }
    cpu->io_cycles = cyc;
    uint16_t v = cpu->bus.read16(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    return v;
}

AOT_HELPER uint32_t aot_r32(m68k_t *cpu, uint32_t addr, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    uint32_t fv;
    if (aot_r32_fast(cpu, a, &fv)) {
        return fv;
    }
    cpu->io_cycles = cyc;
    uint32_t v = cpu->bus.read32(cpu->bus.bus_ctx, a);
    cpu->io_cycles = 0u;
    return v;
}

/*
 * Reads that may reach MMIO return the elapsed cycles in the upper half so
 * bus wait states (Z80 area) advance the block's time. AOT_RX unpacks them;
 * blocks declare `uint64_t aot_t`.
 */
#define AOT_RX(call) (aot_t = (call), cyc = (uint32_t)(aot_t >> 32), (uint32_t)aot_t)

#define AOT_READX(name, fast_fn, val_t, bus_read)                               \
    AOT_HELPER uint64_t name(m68k_t *cpu, uint32_t addr, uint32_t cyc) {        \
        uint32_t a = addr & 0x00FFFFFFu;                                        \
        val_t fv;                                                               \
        if (fast_fn(cpu, a, &fv)) {                                             \
            return ((uint64_t)cyc << 32) | fv;                                  \
        }                                                                       \
        cpu->io_cycles = cyc;                                                   \
        uint32_t v = cpu->bus.bus_read(cpu->bus.bus_ctx, a);                    \
        cyc = cpu->io_cycles;                                                   \
        cpu->io_cycles = 0u;                                                    \
        return ((uint64_t)cyc << 32) | v;                                       \
    }

AOT_READX(aot_r8x, aot_r8_fast, uint8_t, read8)
AOT_READX(aot_r16x, aot_r16_fast, uint16_t, read16)
AOT_READX(aot_r32x, aot_r32_fast, uint32_t, read32)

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
        return cyc;
    }
    AOT_IO_WRITE(cpu->bus.write8(cpu->bus.bus_ctx, a, val));
    return cyc;
}

AOT_HELPER uint32_t aot_w16(m68k_t *cpu, uint32_t addr, uint16_t val, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            aot_be_w16(cpu->bus.fast_wram + off, val);
            return cyc;
        }
        cpu->bus.fast_wram[0xFFFFu] = (uint8_t)(val >> 8);
        cpu->bus.fast_wram[0] = (uint8_t)(val & 0xFFu);
        return cyc;
    }
    AOT_IO_WRITE(cpu->bus.write16(cpu->bus.bus_ctx, a, val));
    return cyc;
}

AOT_HELPER uint32_t aot_w32(m68k_t *cpu, uint32_t addr, uint32_t val, uint32_t cyc) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            aot_be_w32(cpu->bus.fast_wram + off, val);
            return cyc;
        }
        cyc = aot_w16(cpu, a, (uint16_t)(val >> 16), cyc);
        return aot_w16(cpu, a + 2u, (uint16_t)(val & 0xFFFFu), cyc);
    }
    cpu->io_long_move = true;
    AOT_IO_WRITE(cpu->bus.write32(cpu->bus.bus_ctx, a, val));
    cpu->io_long_move = false;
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
 * Closed-form LSL/LSR/ASL/ASR for one size (EXP-0023): result, then C and X
 * from the last bit shifted out, V for ASL when the sign changed during the
 * shift. A zero count clears C and keeps X.
 */
static inline uint32_t aot_shift_fast(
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

/*
 * Cycles from block entry until the next bus refresh delay, or UINT32_MAX when
 * refresh is disabled. Blocks keep this window in a local `rdl`.
 */
AOT_HELPER uint32_t aot_refresh_window(const m68k_t *cpu) {
    if (cpu->refresh_period == 0u) return UINT32_MAX;
    if (cpu->refresh_at <= cpu->cycles) return 0u;
    return (uint32_t)(cpu->refresh_at - cpu->cycles);
}

#ifdef MDRT_TRACE_HOOK
/* Debug builds only: report each translated instruction start (EXP-0019). */
static inline void aot_trace(m68k_t *cpu, uint32_t pc, uint32_t cyc) {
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

/* Charge the 2-cycle refresh delay at an instruction fetch (see m68k_step). */
#define AOT_REFRESH()                              \
    do {                                           \
        if (cyc >= rdl) {                          \
            rdl = cyc + cpu->refresh_period;       \
            cyc += 2u;                             \
        }                                          \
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

#endif /* MDRT_M68K_AOT_H */
