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

static inline bool aot_irq_ready(const m68k_t *cpu) {
    uint8_t mask = (uint8_t)((cpu->sr >> 8) & 7u);
    return cpu->irq_level != 0u && (cpu->irq_level == 7u || cpu->irq_level > mask);
}

AOT_HELPER uint8_t aot_r8(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        return cpu->bus.fast_rom[a];
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        return cpu->bus.fast_wram[a & 0xFFFFu];
    }
    return cpu->bus.read8(cpu->bus.bus_ctx, a);
}

AOT_HELPER uint16_t aot_r16(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        if ((a + 1u) < cpu->bus.fast_rom_size) {
            return aot_be_r16(cpu->bus.fast_rom + a);
        }
        return (uint16_t)(((uint16_t)cpu->bus.fast_rom[a] << 8) | 0xFFu);
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            return aot_be_r16(cpu->bus.fast_wram + off);
        }
        return (uint16_t)(((uint16_t)cpu->bus.fast_wram[0xFFFFu] << 8) | cpu->bus.fast_wram[0]);
    }
    return cpu->bus.read16(cpu->bus.bus_ctx, a);
}

AOT_HELPER uint32_t aot_r32(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if ((a + 3u) < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        const uint8_t *p = cpu->bus.fast_rom + a;
        return ((uint32_t)aot_be_r16(p) << 16) | aot_be_r16(p + 2u);
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            const uint8_t *p = cpu->bus.fast_wram + off;
            return ((uint32_t)aot_be_r16(p) << 16) | aot_be_r16(p + 2u);
        }
        return ((uint32_t)aot_r16(cpu, a) << 16) | aot_r16(cpu, a + 2u);
    }
    return cpu->bus.read32(cpu->bus.bus_ctx, a);
}

AOT_HELPER void aot_w8(m68k_t *cpu, uint32_t addr, uint8_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        cpu->bus.fast_wram[a & 0xFFFFu] = val;
        return;
    }
    cpu->bus.write8(cpu->bus.bus_ctx, a, val);
}

AOT_HELPER void aot_w16(m68k_t *cpu, uint32_t addr, uint16_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            aot_be_w16(cpu->bus.fast_wram + off, val);
            return;
        }
        cpu->bus.fast_wram[0xFFFFu] = (uint8_t)(val >> 8);
        cpu->bus.fast_wram[0] = (uint8_t)(val & 0xFFu);
        return;
    }
    cpu->bus.write16(cpu->bus.bus_ctx, a, val);
}

AOT_HELPER void aot_w32(m68k_t *cpu, uint32_t addr, uint32_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            uint8_t *p = cpu->bus.fast_wram + off;
            aot_be_w16(p, (uint16_t)(val >> 16));
            aot_be_w16(p + 2u, (uint16_t)(val & 0xFFFFu));
            return;
        }
        aot_w16(cpu, a, (uint16_t)(val >> 16));
        aot_w16(cpu, a + 2u, (uint16_t)(val & 0xFFFFu));
        return;
    }
    cpu->bus.write32(cpu->bus.bus_ctx, a, val);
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

static inline void aot_nz_b(m68k_t *cpu, uint32_t val) { aot_nz(cpu, val, 1u); }
static inline void aot_nz_w(m68k_t *cpu, uint32_t val) { aot_nz(cpu, val, 2u); }
static inline void aot_nz_l(m68k_t *cpu, uint32_t val) { aot_nz(cpu, val, 4u); }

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

static inline uint32_t aot_add_b(m68k_t *c, uint32_t d, uint32_t s) { return aot_add(c, d, s, 1u, false, false, true); }
static inline uint32_t aot_add_w(m68k_t *c, uint32_t d, uint32_t s) { return aot_add(c, d, s, 2u, false, false, true); }
static inline uint32_t aot_add_l(m68k_t *c, uint32_t d, uint32_t s) { return aot_add(c, d, s, 4u, false, false, true); }
static inline uint32_t aot_sub_b(m68k_t *c, uint32_t d, uint32_t s) { return aot_sub(c, d, s, 1u, false, false, true); }
static inline uint32_t aot_sub_w(m68k_t *c, uint32_t d, uint32_t s) { return aot_sub(c, d, s, 2u, false, false, true); }
static inline uint32_t aot_sub_l(m68k_t *c, uint32_t d, uint32_t s) { return aot_sub(c, d, s, 4u, false, false, true); }
static inline void aot_cmp_b(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_sub(c, d, s, 1u, false, false, false); }
static inline void aot_cmp_w(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_sub(c, d, s, 2u, false, false, false); }
static inline void aot_cmp_l(m68k_t *c, uint32_t d, uint32_t s) { (void)aot_sub(c, d, s, 4u, false, false, false); }

/* The translator has already latched the address and applied the postincrement. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((__always_inline__))
#endif
static inline void aot_addq_w_mem(m68k_t *cpu, uint32_t addr, uint8_t increment) {
    const uint32_t address = addr & 0x00FFFFFFu;
    const uint16_t offset = (uint16_t)address;
    if (address >= 0xE00000u && offset != 0xFFFFu && cpu->bus.fast_wram != NULL &&
        (address >= cpu->bus.fast_rom_size || cpu->bus.fast_rom == NULL)) {
        uint8_t *const word = cpu->bus.fast_wram + offset;
        const uint16_t value = aot_be_r16(word);
        const uint16_t sum = (uint16_t)aot_add_value(cpu, value, increment, 2u,
                                                    false, false, true);
        aot_be_w16(word, sum);
        return;
    }

    /* Preserve the bus access order and the existing wrapped-word behavior. */
    const uint16_t value = aot_r16(cpu, addr);
    const uint16_t sum = (uint16_t)aot_add_w(cpu, value, increment);
    aot_w16(cpu, addr, sum);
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
    uint32_t base_addr, bool is_long
) {
    uint32_t step = is_long ? 4u : 2u;
    uint32_t count = 0u;
    if (ea_mode == 4u) {
        uint32_t orig_an = cpu->a[ea_reg];
        uint32_t addr = orig_an;
        for (uint32_t i = 0u; i < 16u; i++) {
            if ((mask & (1u << i)) == 0u) continue;
            uint32_t r = 15u - i;
            addr -= step;
            uint32_t val = (r < 8u) ? cpu->d[r] : ((r - 8u == ea_reg) ? orig_an : cpu->a[r - 8u]);
            if (is_long) aot_w32(cpu, addr, val);
            else aot_w16(cpu, addr, (uint16_t)(val & 0xFFFFu));
            count++;
        }
        cpu->a[ea_reg] = addr;
    } else {
        uint32_t addr = base_addr;
        for (uint32_t i = 0u; i < 16u; i++) {
            if ((mask & (1u << i)) == 0u) continue;
            uint32_t val = (i < 8u) ? cpu->d[i] : cpu->a[i - 8u];
            if (is_long) aot_w32(cpu, addr, val);
            else aot_w16(cpu, addr, (uint16_t)(val & 0xFFFFu));
            addr += step;
            count++;
        }
    }
    return 12u + count * (is_long ? 8u : 4u);
}

AOT_HELPER uint32_t aot_movem_load(
    m68k_t *cpu, uint16_t mask, uint8_t ea_mode, uint8_t ea_reg,
    uint32_t base_addr, bool is_long
) {
    uint32_t step = is_long ? 4u : 2u;
    uint32_t count = 0u;
    uint32_t addr = base_addr;
    for (uint32_t i = 0u; i < 16u; i++) {
        if ((mask & (1u << i)) == 0u) continue;
        uint32_t val = is_long
            ? aot_r32(cpu, addr)
            : (uint32_t)(int32_t)(int16_t)aot_r16(cpu, addr);
        addr += step;
        if (i < 8u) cpu->d[i] = val;
        else cpu->a[i - 8u] = val;
        count++;
    }
    if (ea_mode == 3u && (mask & (1u << (8u + ea_reg))) == 0u) {
        cpu->a[ea_reg] = addr;
    }
    return 12u + count * (is_long ? 8u : 4u);
}

AOT_HELPER uint32_t aot_finish(
    m68k_t *cpu, uint32_t exit_pc, uint32_t cyc, uint32_t insns
) {
    cpu->pc = exit_pc;
    cpu->cycles += cyc;
    cpu->instructions += insns;
    return cyc;
}

#endif /* MDRT_M68K_AOT_H */
