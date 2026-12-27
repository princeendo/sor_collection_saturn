#include "m68k.h"
#include "mdrt_profile.h"

#ifdef MDRT_PROFILE
mdrt_profile_t mdrt_profile;
#endif

#include <limits.h>
#include <stddef.h>
#include <string.h>

#define SR_C        0x0001u
#define SR_V        0x0002u
#define SR_Z        0x0004u
#define SR_N        0x0008u
#define SR_X        0x0010u
#define SR_CCR_MASK 0x001Fu
#define SR_IPL_MASK 0x0700u
#define SR_S        0x2000u
#define SR_T        0x8000u
#define SR_VALID    0xA71Fu

typedef enum {
    SZ_B = 1,
    SZ_W = 2,
    SZ_L = 4
} m68k_size_t;

typedef enum {
    EA_NONE = 0,
    EA_DN,
    EA_AN,
    EA_MEM,
    EA_IMM
} ea_kind_t;

typedef struct {
    ea_kind_t kind;
    uint8_t reg;
    uint32_t addr;
    uint32_t imm;
} ea_loc_t;

#define EA_ALLOW_DN   (1u << 0)
#define EA_ALLOW_AN   (1u << 1)
#define EA_ALLOW_MEM  (1u << 2)
#define EA_ALLOW_PCREL (1u << 3)
#define EA_ALLOW_IMM  (1u << 4)
#define EA_ALLOW_PREDEC (1u << 5)
#define EA_ALLOW_POSTINC (1u << 6)

#define EA_DATA_ALT (EA_ALLOW_DN | EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC)
#define EA_MEM_ALT  (EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC)
#define EA_ALT      (EA_ALLOW_DN | EA_ALLOW_AN | EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC)
#define EA_DATA     (EA_ALLOW_DN | EA_ALLOW_MEM | EA_ALLOW_PREDEC | EA_ALLOW_POSTINC | EA_ALLOW_PCREL | EA_ALLOW_IMM)
#define EA_ALL      (EA_DATA | EA_ALLOW_AN)
#define EA_CTRL     (EA_ALLOW_MEM | EA_ALLOW_PCREL)
#define EA_CTRL_ALT (EA_ALLOW_MEM)

#if defined(__GNUC__) || defined(__clang__)
typedef uint16_t __attribute__((__may_alias__)) m68k_u16_alias_t;
#endif

static inline uint16_t fast_be_read16(const uint8_t *p) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 1u) == 0u) {
        return *(const m68k_u16_alias_t *)(const void *)p;
    }
#endif
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

static inline void fast_be_write16(uint8_t *p, uint16_t val) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 1u) == 0u) {
        *(m68k_u16_alias_t *)(void *)p = val;
        return;
    }
#endif
    p[0] = (uint8_t)(val >> 8);
    p[1] = (uint8_t)(val & 0xFFu);
}

#ifdef MDRT_TRACE_HOOK
void (*mdrt_trace_rom_read)(const m68k_t *cpu, uint32_t addr, uint32_t size);
void (*mdrt_trace_rom_fetch)(uint32_t addr, uint32_t size);
void (*mdrt_trace_native)(const m68k_t *cpu, uint32_t entry, bool done);
#define ROM_READ_HOOK(cpu, a, n)                                                   \
    do {                                                                           \
        if (mdrt_trace_rom_read != NULL) mdrt_trace_rom_read((cpu), (a), (n));     \
    } while (0)
#define ROM_FETCH_HOOK(a, n)                                                       \
    do {                                                                           \
        if (mdrt_trace_rom_fetch != NULL) mdrt_trace_rom_fetch((a), (n));          \
    } while (0)
#else
#define ROM_READ_HOOK(cpu, a, n) ((void)0)
#define ROM_FETCH_HOOK(a, n) ((void)0)
#endif

static inline uint8_t read8(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        ROM_READ_HOOK(cpu, a, 1u);
        return cpu->bus.fast_rom[a];
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        return cpu->bus.fast_wram[a & 0xFFFFu];
    }
    return cpu->bus.read8(cpu->bus.bus_ctx, a);
}

static inline uint16_t read16(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        ROM_READ_HOOK(cpu, a, 2u);
        if (a + 1u < cpu->bus.fast_rom_size) {
            return fast_be_read16(cpu->bus.fast_rom + a);
        }
        return (uint16_t)(((uint16_t)cpu->bus.fast_rom[a] << 8) | 0xFFu);
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            return fast_be_read16(cpu->bus.fast_wram + off);
        }
        return (uint16_t)(((uint16_t)cpu->bus.fast_wram[0xFFFFu] << 8) | cpu->bus.fast_wram[0]);
    }
    return cpu->bus.read16(cpu->bus.bus_ctx, a);
}

static inline uint32_t read32(m68k_t *cpu, uint32_t addr) {
    uint32_t a = addr & 0x00FFFFFFu;
    if ((a + 3u) < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        const uint8_t *p = cpu->bus.fast_rom + a;
        ROM_READ_HOOK(cpu, a, 4u);
        return ((uint32_t)fast_be_read16(p) << 16) | fast_be_read16(p + 2u);
    }
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            const uint8_t *p = cpu->bus.fast_wram + off;
            return ((uint32_t)fast_be_read16(p) << 16) | fast_be_read16(p + 2u);
        }
        return ((uint32_t)read16(cpu, a) << 16) | read16(cpu, a + 2u);
    }
    return cpu->bus.read32(cpu->bus.bus_ctx, a);
}

static inline void write8(m68k_t *cpu, uint32_t addr, uint8_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        cpu->bus.fast_wram[a & 0xFFFFu] = val;
        return;
    }
    cpu->bus.write8(cpu->bus.bus_ctx, a, val);
}

static inline void write16(m68k_t *cpu, uint32_t addr, uint16_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off != 0xFFFFu) {
            fast_be_write16(cpu->bus.fast_wram + off, val);
            return;
        }
        cpu->bus.fast_wram[0xFFFFu] = (uint8_t)(val >> 8);
        cpu->bus.fast_wram[0] = (uint8_t)(val & 0xFFu);
        return;
    }
    cpu->bus.write16(cpu->bus.bus_ctx, a, val);
}

static inline void write32(m68k_t *cpu, uint32_t addr, uint32_t val) {
    uint32_t a = addr & 0x00FFFFFFu;
    if (a >= 0xE00000u && cpu->bus.fast_wram != NULL) {
        uint32_t off = a & 0xFFFFu;
        if (off <= 0xFFFCu) {
            uint8_t *p = cpu->bus.fast_wram + off;
            fast_be_write16(p, (uint16_t)(val >> 16));
            fast_be_write16(p + 2u, (uint16_t)(val & 0xFFFFu));
            return;
        }
        write16(cpu, a, (uint16_t)(val >> 16));
        write16(cpu, a + 2u, (uint16_t)(val & 0xFFFFu));
        return;
    }
    cpu->bus.write32(cpu->bus.bus_ctx, a, val);
}

static inline uint16_t fetch16(m68k_t *cpu) {
    uint32_t pc = cpu->pc & 0x00FFFFFFu;
    uint16_t v;
    if ((pc + 1u) < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        ROM_FETCH_HOOK(pc, 2u);
        v = fast_be_read16(cpu->bus.fast_rom + pc);
    } else {
        v = read16(cpu, cpu->pc);
    }
    cpu->pc += 2u;
    return v;
}

static inline uint32_t fetch32(m68k_t *cpu) {
    uint32_t pc = cpu->pc & 0x00FFFFFFu;
    uint32_t v;
    if ((pc + 3u) < cpu->bus.fast_rom_size && cpu->bus.fast_rom != NULL) {
        const uint8_t *p = cpu->bus.fast_rom + pc;
        ROM_FETCH_HOOK(pc, 4u);
        v = ((uint32_t)fast_be_read16(p) << 16) | fast_be_read16(p + 2u);
    } else {
        v = read32(cpu, cpu->pc);
    }
    cpu->pc += 4u;
    return v;
}

static inline uint32_t size_mask(m68k_size_t sz) {
    if (sz == SZ_B) return 0x000000FFu;
    if (sz == SZ_W) return 0x0000FFFFu;
    return 0xFFFFFFFFu;
}

static inline uint32_t size_msb(m68k_size_t sz) {
    if (sz == SZ_B) return 0x00000080u;
    if (sz == SZ_W) return 0x00008000u;
    return 0x80000000u;
}

static inline uint32_t sign_extend(uint32_t val, m68k_size_t sz) {
    if (sz == SZ_B) return (uint32_t)(int32_t)(int8_t)(val & 0xFFu);
    if (sz == SZ_W) return (uint32_t)(int32_t)(int16_t)(val & 0xFFFFu);
    return val;
}

static void set_sr(m68k_t *cpu, uint16_t new_sr) {
    new_sr &= SR_VALID;
    bool old_s = (cpu->sr & SR_S) != 0;
    bool new_s = (new_sr & SR_S) != 0;
    if (old_s != new_s) {
        if (old_s) {
            cpu->ssp = cpu->a[7];
            cpu->a[7] = cpu->usp;
        } else {
            cpu->usp = cpu->a[7];
            cpu->a[7] = cpu->ssp;
        }
    }
    cpu->sr = new_sr;
}

static void set_nz_vc0(m68k_t *cpu, uint32_t val, m68k_size_t sz) {
    uint32_t mask = size_mask(sz);
    uint32_t msb = size_msb(sz);
    uint32_t v = val & mask;
    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(SR_N | SR_Z | SR_V | SR_C));
    if (v & msb) sr |= SR_N;
    if (v == 0u) sr |= SR_Z;
    cpu->sr = sr;
}

enum { IRQ_EVENT_NONE = 0, IRQ_EVENT_CHECK = 1, IRQ_EVENT_DELAY = 2 };

static inline bool m68k_irq_ready(const m68k_t *cpu);

/*
 * An instruction lowered or set the interrupt mask: check once it ends, if
 * an interrupt is ready under the new mask (EXP-0076: otherwise the check
 * takes nothing; the level changes in a run only with a check of its own).
 */
static void sr_written(m68k_t *cpu) {
    if (cpu->irq_on_run_only && cpu->irq_event == IRQ_EVENT_NONE && m68k_irq_ready(cpu)) {
        cpu->irq_event = IRQ_EVENT_CHECK;
        cpu->irq_event_at = m68k_now(cpu);
    }
}

static uint32_t fault_op(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    cpu->fault_native = cpu->native_active;
    cpu->faulted = true;
    cpu->fault_opcode = op;
    cpu->fault_pc = op_pc;
    return 0u;
}

static uint32_t raise_exception(m68k_t *cpu, uint8_t vector, uint32_t saved_pc, uint32_t cycles) {
    uint16_t old_sr = cpu->sr;
    set_sr(cpu, (uint16_t)((old_sr & (uint16_t)~SR_T) | SR_S));
    cpu->a[7] -= 4u;
    write32(cpu, cpu->a[7], saved_pc);
    cpu->a[7] -= 2u;
    write16(cpu, cpu->a[7], old_sr);
    cpu->pc = read32(cpu, (uint32_t)vector * 4u);
    return cycles;
}

static uint32_t calc_index(m68k_t *cpu, uint16_t ext) {
    uint8_t xreg = (uint8_t)((ext >> 12) & 7u);
    uint32_t xval = (ext & 0x8000u) ? cpu->a[xreg] : cpu->d[xreg];
    if ((ext & 0x0800u) == 0u) {
        xval = (uint32_t)(int32_t)(int16_t)(xval & 0xFFFFu);
    }
    int32_t disp = (int32_t)(int8_t)(ext & 0xFFu);
    return (uint32_t)disp + xval;
}

/*
 * Instruction timing follows the M68000 User's Manual, Section 8 (clock
 * periods, no wait states). Index: 0 Dn, 1 An, 2 (An), 3 (An)+, 4 -(An),
 * 5 d16(An), 6 d8(An,Xn), 7 abs.W, 8 abs.L, 9 d16(PC), 10 d8(PC,Xn), 11 #imm.
 */
static inline uint32_t ea_index(uint8_t ea) {
    uint8_t mode = (uint8_t)((ea >> 3) & 7u);
    return (mode < 7u) ? mode : 7u + (ea & 7u);
}

/* Effective address calculation time (Table 8-1). Long adds one bus cycle. */
static inline uint32_t ea_time(uint8_t ea, m68k_size_t sz) {
    static const uint8_t k_bw[12] = { 0u, 0u, 4u, 4u, 6u, 8u, 10u, 8u, 12u, 8u, 10u, 4u };
    uint32_t idx = ea_index(ea);
    if (idx >= 12u) return 0u;
    return k_bw[idx] + ((sz == SZ_L && idx >= 2u) ? 4u : 0u);
}

/* MOVE destination time: -(An) costs the same as (An) (Tables 8-2, 8-3). */
static inline uint32_t move_dst_time(uint8_t ea, m68k_size_t sz) {
    return (ea_index(ea) == 4u) ? ea_time((uint8_t)(0x10u | (ea & 7u)), sz) : ea_time(ea, sz);
}

/* Control addressing totals (Table 8-11): (An), d16(An), d8(An,Xn), abs.W, abs.L, d16(PC), d8(PC,Xn). */
enum { CTRL_LEA = 0, CTRL_PEA, CTRL_JMP, CTRL_JSR, CTRL_MOVEM_R, CTRL_MOVEM_M };
static inline uint32_t ctrl_time(uint8_t ea, unsigned kind) {
    static const uint8_t k_ctrl[6][12] = {
        /*           Dn An (An) (An)+ -(An) d16 idx  absW absL pc16 pcidx imm */
        [CTRL_LEA] = { 0, 0, 4,  0,    0,    8,  12,  8,   12,  8,   12,   0 },
        [CTRL_PEA] = { 0, 0, 12, 0,    0,    16, 20,  16,  20,  16,  20,   0 },
        [CTRL_JMP] = { 0, 0, 8,  0,    0,    10, 14,  10,  12,  10,  14,   0 },
        [CTRL_JSR] = { 0, 0, 16, 0,    0,    18, 22,  18,  20,  18,  22,   0 },
        [CTRL_MOVEM_R] = { 0, 0, 12, 12, 0,  16, 18,  16,  20,  16,  18,   0 },
        [CTRL_MOVEM_M] = { 0, 0, 8,  0,  8,  12, 14,  12,  16,  0,   0,    0 },
    };
    uint32_t idx = ea_index(ea);
    return (idx < 12u) ? k_ctrl[kind][idx] : 0u;
}

/* <ea>,Dn long ALU forms take 8 instead of 6 for register and immediate sources. */
static inline uint32_t alu_long_to_reg_base(uint8_t ea) {
    uint32_t idx = ea_index(ea);
    return (idx <= 1u || idx == 11u) ? 8u : 6u;
}

static inline uint32_t popcount16(uint32_t v) {
    v &= 0xFFFFu;
    uint32_t n = 0u;
    while (v != 0u) {
        v &= v - 1u;
        n++;
    }
    return n;
}

/* MULU: 38 + 2n, n = set bits of the source. MULS: n = 01/10 transitions of source:0. */
static inline uint32_t mul_time(uint16_t src, bool is_signed) {
    if (!is_signed) return 38u + 2u * popcount16(src);
    uint32_t v = (uint32_t)src << 1;
    return 38u + 2u * popcount16((v ^ (v >> 1)) & 0xFFFFu);
}

/*
 * Exact DIVU/DIVS times follow the published microcode analysis of the
 * non-restoring division loop (see docs/references.md, 68000 division timing).
 */
static uint32_t divu_time(uint32_t dividend, uint16_t divisor) {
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

static uint32_t divs_time(int32_t dividend, int16_t divisor) {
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

/*
 * Long-running instructions (DIVU/DIVS, register shifts and MOVEM.L) let one
 * refresh slot pass without a delay when their variable part reaches it.
 * cpu->cycles already includes any refresh delay charged at the fetch.
 */
static inline void refresh_skip(m68k_t *cpu, uint32_t variable_cycles) {
    if (cpu->refresh_period != 0u && cpu->cycles + variable_cycles >= cpu->refresh_at) {
        cpu->refresh_at += cpu->refresh_period;
    }
}

static bool ea_resolve(m68k_t *cpu, uint8_t ea, m68k_size_t sz, uint32_t allow, ea_loc_t *loc) {
    uint8_t mode = (uint8_t)((ea >> 3) & 7u);
    uint8_t reg = (uint8_t)(ea & 7u);
    loc->reg = reg;
    loc->addr = 0u;
    loc->imm = 0u;

    switch (mode) {
    case 0:
        if ((allow & EA_ALLOW_DN) == 0u) return false;
        loc->kind = EA_DN;
        return true;
    case 1:
        if ((allow & EA_ALLOW_AN) == 0u || sz == SZ_B) return false;
        loc->kind = EA_AN;
        return true;
    case 2:
        if ((allow & EA_ALLOW_MEM) == 0u) return false;
        loc->kind = EA_MEM;
        loc->addr = cpu->a[reg];
        return true;
    case 3:
        if ((allow & EA_ALLOW_POSTINC) == 0u) return false;
        loc->kind = EA_MEM;
        loc->addr = cpu->a[reg];
        cpu->a[reg] += (sz == SZ_B && reg == 7u) ? 2u : (uint32_t)sz;
        return true;
    case 4:
        if ((allow & EA_ALLOW_PREDEC) == 0u) return false;
        loc->kind = EA_MEM;
        cpu->a[reg] -= (sz == SZ_B && reg == 7u) ? 2u : (uint32_t)sz;
        loc->addr = cpu->a[reg];
        return true;
    case 5: {
        if ((allow & EA_ALLOW_MEM) == 0u) return false;
        int16_t d16 = (int16_t)fetch16(cpu);
        loc->kind = EA_MEM;
        loc->addr = cpu->a[reg] + (uint32_t)(int32_t)d16;
        return true;
    }
    case 6: {
        if ((allow & EA_ALLOW_MEM) == 0u) return false;
        uint16_t ext = fetch16(cpu);
        loc->kind = EA_MEM;
        loc->addr = cpu->a[reg] + calc_index(cpu, ext);
        return true;
    }
    case 7:
        switch (reg) {
        case 0: {
            if ((allow & EA_ALLOW_MEM) == 0u) return false;
            int16_t w = (int16_t)fetch16(cpu);
            loc->kind = EA_MEM;
            loc->addr = (uint32_t)(int32_t)w;
            return true;
        }
        case 1:
            if ((allow & EA_ALLOW_MEM) == 0u) return false;
            loc->kind = EA_MEM;
            loc->addr = fetch32(cpu);
            return true;
        case 2: {
            if ((allow & EA_ALLOW_PCREL) == 0u) return false;
            uint32_t base = cpu->pc;
            int16_t d16 = (int16_t)fetch16(cpu);
            loc->kind = EA_MEM;
            loc->addr = base + (uint32_t)(int32_t)d16;
            return true;
        }
        case 3: {
            if ((allow & EA_ALLOW_PCREL) == 0u) return false;
            uint32_t base = cpu->pc;
            uint16_t ext = fetch16(cpu);
            loc->kind = EA_MEM;
            loc->addr = base + calc_index(cpu, ext);
            return true;
        }
        case 4:
            if ((allow & EA_ALLOW_IMM) == 0u) return false;
            loc->kind = EA_IMM;
            if (sz == SZ_B) {
                loc->imm = fetch16(cpu) & 0x00FFu;
            } else if (sz == SZ_W) {
                loc->imm = fetch16(cpu);
            } else {
                loc->imm = fetch32(cpu);
            }
            return true;
        default:
            return false;
        }
    default:
        return false;
    }
}

static uint32_t ea_read(m68k_t *cpu, const ea_loc_t *loc, m68k_size_t sz) {
    uint32_t mask = size_mask(sz);
    switch (loc->kind) {
    case EA_DN:
        return cpu->d[loc->reg] & mask;
    case EA_AN:
        return cpu->a[loc->reg] & mask;
    case EA_MEM:
        if (sz == SZ_B) return read8(cpu, loc->addr);
        if (sz == SZ_W) return read16(cpu, loc->addr);
        return read32(cpu, loc->addr);
    case EA_IMM:
        return loc->imm & mask;
    default:
        return 0u;
    }
}

static void ea_write(m68k_t *cpu, const ea_loc_t *loc, m68k_size_t sz, uint32_t val) {
    switch (loc->kind) {
    case EA_DN:
        if (sz == SZ_B) {
            cpu->d[loc->reg] = (cpu->d[loc->reg] & 0xFFFFFF00u) | (val & 0x000000FFu);
        } else if (sz == SZ_W) {
            cpu->d[loc->reg] = (cpu->d[loc->reg] & 0xFFFF0000u) | (val & 0x0000FFFFu);
        } else {
            cpu->d[loc->reg] = val;
        }
        break;
    case EA_AN:
        cpu->a[loc->reg] = (sz == SZ_W) ? sign_extend(val, SZ_W) : val;
        break;
    case EA_MEM:
        if (sz == SZ_B) {
            write8(cpu, loc->addr, (uint8_t)(val & 0xFFu));
        } else if (sz == SZ_W) {
            write16(cpu, loc->addr, (uint16_t)(val & 0xFFFFu));
        } else {
            write32(cpu, loc->addr, val);
        }
        break;
    default:
        break;
    }
}

static uint32_t alu_add(m68k_t *cpu, uint32_t dst, uint32_t src, m68k_size_t sz,
                        bool with_x, bool keep_z_if_zero, bool update_x) {
    uint32_t mask = size_mask(sz);
    uint32_t msb = size_msb(sz);
    uint64_t x_in = (with_x && (cpu->sr & SR_X)) ? 1ULL : 0ULL;
    uint32_t d = dst & mask;
    uint32_t s = src & mask;
    uint64_t sum = (uint64_t)d + (uint64_t)s + x_in;
    uint32_t res = (uint32_t)(sum & mask);

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(SR_N | SR_V | SR_C | (update_x ? SR_X : 0u) | (keep_z_if_zero ? 0u : SR_Z)));
    if (sum > mask) {
        sr |= SR_C;
        if (update_x) sr |= SR_X;
    }
    if (((~(d ^ s)) & (d ^ res)) & msb) sr |= SR_V;
    if (res & msb) sr |= SR_N;
    if (keep_z_if_zero) {
        if (res != 0u) sr &= (uint16_t)~SR_Z;
    } else {
        if (res == 0u) sr |= SR_Z;
    }
    cpu->sr = sr;
    return res;
}

static uint32_t alu_sub(m68k_t *cpu, uint32_t dst, uint32_t src, m68k_size_t sz,
                        bool with_x, bool keep_z_if_zero, bool update_x) {
    uint32_t mask = size_mask(sz);
    uint32_t msb = size_msb(sz);
    uint64_t x_in = (with_x && (cpu->sr & SR_X)) ? 1ULL : 0ULL;
    uint32_t d = dst & mask;
    uint32_t s = src & mask;
    uint64_t sub = (uint64_t)s + x_in;
    uint32_t res = (uint32_t)(((uint64_t)d - sub) & mask);

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(SR_N | SR_V | SR_C | (update_x ? SR_X : 0u) | (keep_z_if_zero ? 0u : SR_Z)));
    if ((uint64_t)d < sub) {
        sr |= SR_C;
        if (update_x) sr |= SR_X;
    }
    if (((d ^ s) & (d ^ res)) & msb) sr |= SR_V;
    if (res & msb) sr |= SR_N;
    if (keep_z_if_zero) {
        if (res != 0u) sr &= (uint16_t)~SR_Z;
    } else {
        if (res == 0u) sr |= SR_Z;
    }
    cpu->sr = sr;
    return res;
}

static uint8_t bcd_add(m68k_t *cpu, uint8_t dst, uint8_t src) {
    int x = (cpu->sr & SR_X) ? 1 : 0;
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
    cpu->sr &= (uint16_t)~(SR_X | SR_C | SR_V | SR_N);
    if (c) cpu->sr |= (SR_X | SR_C);
    if (out != 0u) cpu->sr &= (uint16_t)~SR_Z;
    if (out & 0x80u) cpu->sr |= SR_N;
    return out;
}

static uint8_t bcd_sub(m68k_t *cpu, uint8_t dst, uint8_t src) {
    int x = (cpu->sr & SR_X) ? 1 : 0;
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
    cpu->sr &= (uint16_t)~(SR_X | SR_C | SR_V | SR_N);
    if (c) cpu->sr |= (SR_X | SR_C);
    if (out != 0u) cpu->sr &= (uint16_t)~SR_Z;
    if (out & 0x80u) cpu->sr |= SR_N;
    return out;
}

static bool eval_cc(const m68k_t *cpu, uint8_t cc) {
    bool c = (cpu->sr & SR_C) != 0;
    bool v = (cpu->sr & SR_V) != 0;
    bool z = (cpu->sr & SR_Z) != 0;
    bool n = (cpu->sr & SR_N) != 0;
    switch (cc & 0x0Fu) {
    case 0x0: return true;
    case 0x1: return false;
    case 0x2: return !c && !z;
    case 0x3: return c || z;
    case 0x4: return !c;
    case 0x5: return c;
    case 0x6: return !z;
    case 0x7: return z;
    case 0x8: return !v;
    case 0x9: return v;
    case 0xA: return !n;
    case 0xB: return n;
    case 0xC: return n == v;
    case 0xD: return n != v;
    case 0xE: return !z && (n == v);
    case 0xF: return z || (n != v);
    default: return false;
    }
}

static bool decode_sz2(uint8_t bits, m68k_size_t *out) {
    switch (bits & 3u) {
    case 0: *out = SZ_B; return true;
    case 1: *out = SZ_W; return true;
    case 2: *out = SZ_L; return true;
    default: return false;
    }
}

static uint32_t do_shift(m68k_t *cpu, uint8_t type, bool left, m68k_size_t sz, uint32_t val, uint32_t count) {
    uint32_t mask = size_mask(sz);
    uint32_t msb = size_msb(sz);
    val &= mask;

    if (count == 0u) {
        uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(SR_N | SR_Z | SR_V | SR_C));
        if (val & msb) sr |= SR_N;
        if (val == 0u) sr |= SR_Z;
        if (type == 2u && (sr & SR_X)) sr |= SR_C;
        cpu->sr = sr;
        return val;
    }

    bool c_flag = false;
    bool v_flag = false;
    bool x_flag = (cpu->sr & SR_X) != 0;
    bool update_x = (type != 3u);

    for (uint32_t i = 0u; i < count; i++) {
        switch (type) {
        case 0: /* AS */
            if (left) {
                bool out = (val & msb) != 0;
                val = (val << 1) & mask;
                if (((val & msb) != 0) != out) v_flag = true;
                c_flag = out;
            } else {
                bool out = (val & 1u) != 0;
                uint32_t sign = val & msb;
                val = (val >> 1) | sign;
                c_flag = out;
            }
            x_flag = c_flag;
            break;
        case 1: /* LS */
            if (left) {
                c_flag = (val & msb) != 0;
                val = (val << 1) & mask;
            } else {
                c_flag = (val & 1u) != 0;
                val = val >> 1;
            }
            x_flag = c_flag;
            break;
        case 2: /* ROX */
            if (left) {
                bool out = (val & msb) != 0;
                val = ((val << 1) & mask) | (x_flag ? 1u : 0u);
                x_flag = out;
                c_flag = out;
            } else {
                bool out = (val & 1u) != 0;
                val = (val >> 1) | (x_flag ? msb : 0u);
                x_flag = out;
                c_flag = out;
            }
            break;
        case 3: /* RO */
        default:
            if (left) {
                c_flag = (val & msb) != 0;
                val = ((val << 1) & mask) | (c_flag ? 1u : 0u);
            } else {
                c_flag = (val & 1u) != 0;
                val = (val >> 1) | (c_flag ? msb : 0u);
            }
            break;
        }
    }

    uint16_t sr = (uint16_t)(cpu->sr & (uint16_t)~(SR_N | SR_Z | SR_V | SR_C | (update_x ? SR_X : 0u)));
    if (val & msb) sr |= SR_N;
    if (val == 0u) sr |= SR_Z;
    if (v_flag) sr |= SR_V;
    if (c_flag) sr |= SR_C;
    if (update_x && x_flag) sr |= SR_X;
    cpu->sr = sr;
    return val;
}

/* ADD/SUB/AND/OR <ea>,Dn and Dn,<ea> (Table 8-4). */
static uint32_t logic_time(uint8_t ea, m68k_size_t sz, bool to_ea) {
    if (to_ea) return ((sz == SZ_L) ? 12u : 8u) + ea_time(ea, sz);
    return ((sz == SZ_L) ? alu_long_to_reg_base(ea) : 4u) + ea_time(ea, sz);
}

m68k_native_fn m68k_native_at(const m68k_t *cpu, uint32_t pc) {
    const uint32_t key = pc & 0x00FFFFFFu;
    uint32_t lo = 0u;
    uint32_t hi = cpu->native_count;
    while (lo < hi) {
        const uint32_t mid = lo + (hi - lo) / 2u;
        const uint32_t at = cpu->natives[mid].pc;
        if (at == key) return cpu->natives[mid].fn;
        if (at < key) lo = mid + 1u;
        else hi = mid;
    }
    return NULL;
}

/*
 * A BSR or JSR to a native routine (see m68k_native_fn): run it in place of
 * the call, the body and the RTS. call_cyc is the call instruction's own
 * time; returns it plus the body's and the RTS's. Bus refreshes due inside
 * that time are charged as the routine passes time to the bus (nat_spend)
 * and here for the rest (m68k_native_refresh).
 */
static uint32_t native_call(m68k_t *cpu, m68k_native_fn fn, uint32_t target, uint32_t call_cyc) {
    cpu->native_calls_total++;
    cpu->native_call_cyc = call_cyc; /* EXP-0100: nat_body_budget */
    /* Bus time the routine moves forward (wait states, halts) goes into io_cycles. */
    /* The routine may hand itself back before it changes anything (nat_decline). */
    cpu->native_decline_pc = target & 0x00FFFFFFu;
    cpu->native_declined = false;
    cpu->native_handoff_pc = 0u;
    const uint32_t entry_sp = cpu->a[7];
    const uint32_t outer = cpu->native_active;
    cpu->native_active = target & 0x00FFFFFFu;
    cpu->native_halts_seen = cpu->halts_total;
    MDRT_PROF_BEGIN(prof_native);
#ifdef MDRT_TRACE_HOOK
    if (mdrt_trace_native != NULL) mdrt_trace_native(cpu, target & 0x00FFFFFFu, false);
#endif
    const uint32_t body = fn(cpu);
    MDRT_PROF_NATIVE_END(prof_native, cpu, fn);
    cpu->native_active = outer;
    cpu->native_decline_pc = 0u;
    const uint32_t handoff = cpu->faulted ? 0u : cpu->native_handoff_pc;
    cpu->native_handoff_pc = 0u;
    if (cpu->native_declined) {
        /* The 68000 routine runs instead: the call as the 68000 makes it. */
        cpu->native_declined = false;
        cpu->native_calls_total--;
        cpu->native_declines_total++;
        cpu->a[7] -= 4u;
        write32(cpu, cpu->a[7], cpu->pc);
        cpu->pc = target & 0x00FFFFFFu;
        return call_cyc;
    }
#ifdef MDRT_TRACE_HOOK
    if (mdrt_trace_native != NULL && handoff == 0u && !cpu->faulted) {
        mdrt_trace_native(cpu, target & 0x00FFFFFFu, true);
    }
#endif
    /* Handed off part way (EXP-0060): the RTS is the 68000 code's to run. */
    const uint32_t total = call_cyc + body + (handoff != 0u ? 0u : 16u);
    m68k_native_refresh(cpu, total, true);
    if (handoff != 0u) {
        /* The rest as 68000 code, with the return address the call pushes. */
        write32(cpu, entry_sp - 4u, cpu->pc);
        cpu->pc = handoff;
        cpu->native_handoffs_total++;
    }
    return total;
}

static uint32_t exec_group0(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    /* MOVEP */
    if ((op & 0xF138u) == 0x0108u) {
        uint8_t dreg = (uint8_t)((op >> 9) & 7u);
        uint8_t areg = (uint8_t)(op & 7u);
        uint8_t opmode = (uint8_t)((op >> 6) & 7u);
        int16_t disp = (int16_t)fetch16(cpu);
        uint32_t addr = cpu->a[areg] + (uint32_t)(int32_t)disp;
        switch (opmode) {
        case 4: {
            uint16_t v = (uint16_t)(((uint16_t)read8(cpu, addr) << 8) | read8(cpu, addr + 2u));
            cpu->d[dreg] = (cpu->d[dreg] & 0xFFFF0000u) | v;
            return 16u;
        }
        case 5: {
            uint32_t v = ((uint32_t)read8(cpu, addr) << 24) |
                         ((uint32_t)read8(cpu, addr + 2u) << 16) |
                         ((uint32_t)read8(cpu, addr + 4u) << 8) |
                         (uint32_t)read8(cpu, addr + 6u);
            cpu->d[dreg] = v;
            return 24u;
        }
        case 6: {
            uint16_t v = (uint16_t)(cpu->d[dreg] & 0xFFFFu);
            write8(cpu, addr, (uint8_t)(v >> 8));
            write8(cpu, addr + 2u, (uint8_t)(v & 0xFFu));
            return 16u;
        }
        case 7: {
            uint32_t v = cpu->d[dreg];
            write8(cpu, addr, (uint8_t)(v >> 24));
            write8(cpu, addr + 2u, (uint8_t)((v >> 16) & 0xFFu));
            write8(cpu, addr + 4u, (uint8_t)((v >> 8) & 0xFFu));
            write8(cpu, addr + 6u, (uint8_t)(v & 0xFFu));
            return 24u;
        }
        default:
            return fault_op(cpu, op, op_pc);
        }
    }

    /* Dynamic bit op: BTST/BCHG/BCLR/BSET Dn, <ea> */
    if ((op & 0x0100u) != 0u) {
        uint8_t bit_op = (uint8_t)((op >> 6) & 3u);
        uint32_t bitnum = cpu->d[(op >> 9) & 7u];
        uint8_t ea = (uint8_t)(op & 0x3Fu);
        uint8_t mode = (uint8_t)((ea >> 3) & 7u);
        m68k_size_t sz = (mode == 0u) ? SZ_L : SZ_B;
        uint32_t allow = (bit_op == 0u) ? EA_DATA : EA_DATA_ALT;
        ea_loc_t loc;
        if (!ea_resolve(cpu, ea, sz, allow, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t val = ea_read(cpu, &loc, sz);
        uint32_t bit = bitnum & ((loc.kind == EA_DN) ? 31u : 7u);
        uint32_t bmask = 1u << bit;
        if ((val & bmask) == 0u) cpu->sr |= SR_Z;
        else cpu->sr &= (uint16_t)~SR_Z;
        if (bit_op == 1u) ea_write(cpu, &loc, sz, val ^ bmask);
        else if (bit_op == 2u) ea_write(cpu, &loc, sz, val & ~bmask);
        else if (bit_op == 3u) ea_write(cpu, &loc, sz, val | bmask);
        if (loc.kind == EA_DN) {
            if (bit_op == 0u) return 6u;
            return ((bit_op == 2u) ? 8u : 6u) + ((bit >= 16u) ? 2u : 0u);
        }
        return ((bit_op == 0u) ? 4u : 8u) + ea_time(ea, SZ_B);
    }

    /* Static bit op: BTST/BCHG/BCLR/BSET #imm, <ea> */
    if ((op & 0xFF00u) == 0x0800u) {
        uint8_t bit_op = (uint8_t)((op >> 6) & 3u);
        uint32_t bitnum = fetch16(cpu) & 0xFFu;
        uint8_t ea = (uint8_t)(op & 0x3Fu);
        uint8_t mode = (uint8_t)((ea >> 3) & 7u);
        m68k_size_t sz = (mode == 0u) ? SZ_L : SZ_B;
        uint32_t allow = (bit_op == 0u) ? (EA_DATA & ~EA_ALLOW_IMM) : EA_DATA_ALT;
        ea_loc_t loc;
        if (!ea_resolve(cpu, ea, sz, allow, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t val = ea_read(cpu, &loc, sz);
        uint32_t bit = bitnum & ((loc.kind == EA_DN) ? 31u : 7u);
        uint32_t bmask = 1u << bit;
        if ((val & bmask) == 0u) cpu->sr |= SR_Z;
        else cpu->sr &= (uint16_t)~SR_Z;
        if (bit_op == 1u) ea_write(cpu, &loc, sz, val ^ bmask);
        else if (bit_op == 2u) ea_write(cpu, &loc, sz, val & ~bmask);
        else if (bit_op == 3u) ea_write(cpu, &loc, sz, val | bmask);
        if (loc.kind == EA_DN) {
            if (bit_op == 0u) return 10u;
            return ((bit_op == 2u) ? 12u : 10u) + ((bit >= 16u) ? 2u : 0u);
        }
        return ((bit_op == 0u) ? 8u : 12u) + ea_time(ea, SZ_B);
    }

    /* CCR / SR immediate variants */
    if (op == 0x003Cu || op == 0x023Cu || op == 0x0A3Cu) {
        uint16_t imm = (uint16_t)(fetch16(cpu) & SR_CCR_MASK);
        uint16_t ccr = cpu->sr & SR_CCR_MASK;
        if (op == 0x003Cu) ccr |= imm;
        else if (op == 0x023Cu) ccr &= imm;
        else ccr ^= imm;
        set_sr(cpu, (uint16_t)((cpu->sr & (uint16_t)~SR_CCR_MASK) | ccr));
        return 20u;
    }
    if (op == 0x007Cu || op == 0x027Cu || op == 0x0A7Cu) {
        if ((cpu->sr & SR_S) == 0u) {
            return raise_exception(cpu, 8u, op_pc, 34u);
        }
        uint16_t imm = fetch16(cpu);
        if (op == 0x007Cu) set_sr(cpu, cpu->sr | imm);
        else if (op == 0x027Cu) set_sr(cpu, cpu->sr & imm);
        else set_sr(cpu, cpu->sr ^ imm);
        sr_written(cpu);
        return 20u;
    }

    /* ORI / ANDI / SUBI / ADDI / EORI / CMPI */
    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    uint8_t kind = (uint8_t)((op >> 9) & 7u);
    if (kind == 7u) return fault_op(cpu, op, op_pc);

    uint32_t imm = (sz == SZ_B) ? (fetch16(cpu) & 0x00FFu)
                   : (sz == SZ_W) ? fetch16(cpu)
                                  : fetch32(cpu);
    uint32_t allow = (kind == 6u) ? (EA_DATA & ~EA_ALLOW_IMM) : EA_DATA_ALT;
    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, allow, &loc)) return fault_op(cpu, op, op_pc);
    uint32_t dst = ea_read(cpu, &loc, sz);

    switch (kind) {
    case 0: { /* ORI */
        uint32_t res = dst | imm;
        ea_write(cpu, &loc, sz, res);
        set_nz_vc0(cpu, res, sz);
        break;
    }
    case 1: { /* ANDI */
        uint32_t res = dst & imm;
        ea_write(cpu, &loc, sz, res);
        set_nz_vc0(cpu, res, sz);
        break;
    }
    case 2: { /* SUBI */
        uint32_t res = alu_sub(cpu, dst, imm, sz, false, false, true);
        ea_write(cpu, &loc, sz, res);
        break;
    }
    case 3: { /* ADDI */
        uint32_t res = alu_add(cpu, dst, imm, sz, false, false, true);
        ea_write(cpu, &loc, sz, res);
        break;
    }
    case 5: { /* EORI */
        uint32_t res = dst ^ imm;
        ea_write(cpu, &loc, sz, res);
        set_nz_vc0(cpu, res, sz);
        break;
    }
    case 6: /* CMPI */
        (void)alu_sub(cpu, dst, imm, sz, false, false, false);
        break;
    default:
        return fault_op(cpu, op, op_pc);
    }
    if (loc.kind == EA_DN) {
        if (sz != SZ_L) return 8u;
        return (kind == 6u) ? 14u : 16u;
    }
    if (kind == 6u) return ((sz == SZ_L) ? 12u : 8u) + ea_time((uint8_t)(op & 0x3Fu), sz);
    return ((sz == SZ_L) ? 20u : 12u) + ea_time((uint8_t)(op & 0x3Fu), sz);
}

static uint32_t exec_move(m68k_t *cpu, uint16_t op, uint32_t op_pc, m68k_size_t sz) {
    uint8_t src_ea = (uint8_t)(op & 0x3Fu);
    uint8_t dst_reg = (uint8_t)((op >> 9) & 7u);
    uint8_t dst_mode = (uint8_t)((op >> 6) & 7u);
    uint8_t dst_ea = (uint8_t)((dst_mode << 3) | dst_reg);

    ea_loc_t src_loc;
    if (!ea_resolve(cpu, src_ea, sz, EA_ALL, &src_loc)) return fault_op(cpu, op, op_pc);
    uint32_t val = ea_read(cpu, &src_loc, sz);

    if (dst_mode == 1u) {
        if (sz == SZ_B) return fault_op(cpu, op, op_pc);
        cpu->a[dst_reg] = (sz == SZ_W) ? sign_extend(val, SZ_W) : val;
        return 4u + ea_time(src_ea, sz);
    }

    ea_loc_t dst_loc;
    if (!ea_resolve(cpu, dst_ea, sz, EA_DATA_ALT, &dst_loc)) return fault_op(cpu, op, op_pc);
    ea_write(cpu, &dst_loc, sz, val);
    set_nz_vc0(cpu, val, sz);
    return 4u + ea_time(src_ea, sz) + move_dst_time(dst_ea, sz);
}

static uint32_t exec_group4(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    if (op == 0x4AFCu) {
        return fault_op(cpu, op, op_pc);
    }

    /* CHK.W <ea>, Dn */
    if ((op & 0xF1C0u) == 0x4180u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA, &loc)) return fault_op(cpu, op, op_pc);
        int16_t bound = (int16_t)ea_read(cpu, &loc, SZ_W);
        int16_t val = (int16_t)(cpu->d[(op >> 9) & 7u] & 0xFFFFu);
        cpu->sr &= (uint16_t)~(SR_N | SR_Z | SR_V | SR_C);
        if (val == 0) cpu->sr |= SR_Z;
        uint32_t ea_cyc = ea_time((uint8_t)(op & 0x3Fu), SZ_W);
        if (val < 0) {
            cpu->sr |= SR_N;
            return raise_exception(cpu, 6u, cpu->pc, 40u + ea_cyc);
        }
        if (val > bound) {
            return raise_exception(cpu, 6u, cpu->pc, 40u + ea_cyc);
        }
        return 10u + ea_cyc;
    }

    /* LEA <ea>, An */
    if ((op & 0xF1C0u) == 0x41C0u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_L, EA_CTRL, &loc)) return fault_op(cpu, op, op_pc);
        cpu->a[(op >> 9) & 7u] = loc.addr;
        return ctrl_time((uint8_t)(op & 0x3Fu), CTRL_LEA);
    }

    /* MOVE from SR / to CCR / to SR */
    if ((op & 0xFFC0u) == 0x40C0u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
        ea_write(cpu, &loc, SZ_W, cpu->sr);
        return (loc.kind == EA_DN) ? 6u : 8u + ea_time((uint8_t)(op & 0x3Fu), SZ_W);
    }
    if ((op & 0xFFC0u) == 0x44C0u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA, &loc)) return fault_op(cpu, op, op_pc);
        uint16_t v = (uint16_t)(ea_read(cpu, &loc, SZ_W) & SR_CCR_MASK);
        set_sr(cpu, (uint16_t)((cpu->sr & (uint16_t)~SR_CCR_MASK) | v));
        return 12u + ea_time((uint8_t)(op & 0x3Fu), SZ_W);
    }
    if ((op & 0xFFC0u) == 0x46C0u) {
        if ((cpu->sr & SR_S) == 0u) return raise_exception(cpu, 8u, op_pc, 34u);
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA, &loc)) return fault_op(cpu, op, op_pc);
        uint16_t v = (uint16_t)ea_read(cpu, &loc, SZ_W);
        set_sr(cpu, v);
        sr_written(cpu);
        return 12u + ea_time((uint8_t)(op & 0x3Fu), SZ_W);
    }

    /* NEGX / CLR / NEG / NOT */
    if ((op & 0xF900u) == 0x4000u && (op & 0x00C0u) != 0x00C0u) {
        m68k_size_t sz;
        if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
        uint8_t subop = (uint8_t)((op >> 9) & 3u);
        if (subop == 1u) { /* CLR */
            ea_write(cpu, &loc, sz, 0u);
            set_nz_vc0(cpu, 0u, sz);
        } else {
            uint32_t v = ea_read(cpu, &loc, sz);
            uint32_t res;
            if (subop == 0u) { /* NEGX */
                res = alu_sub(cpu, 0u, v, sz, true, true, true);
            } else if (subop == 2u) { /* NEG */
                res = alu_sub(cpu, 0u, v, sz, false, false, true);
            } else { /* NOT */
                res = ~v & size_mask(sz);
                set_nz_vc0(cpu, res, sz);
            }
            ea_write(cpu, &loc, sz, res);
        }
        if (loc.kind == EA_DN) return (sz == SZ_L) ? 6u : 4u;
        return ((sz == SZ_L) ? 12u : 8u) + ea_time((uint8_t)(op & 0x3Fu), sz);
    }

    /* NBCD */
    if ((op & 0xFFC0u) == 0x4800u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_B, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
        uint8_t v = (uint8_t)ea_read(cpu, &loc, SZ_B);
        uint8_t res = bcd_sub(cpu, 0u, v);
        ea_write(cpu, &loc, SZ_B, res);
        return (loc.kind == EA_DN) ? 6u : 8u + ea_time((uint8_t)(op & 0x3Fu), SZ_B);
    }

    /* SWAP / PEA */
    if ((op & 0xFFF8u) == 0x4840u) {
        uint8_t reg = (uint8_t)(op & 7u);
        uint32_t v = cpu->d[reg];
        uint32_t res = (v >> 16) | (v << 16);
        cpu->d[reg] = res;
        set_nz_vc0(cpu, res, SZ_L);
        return 4u;
    }
    if ((op & 0xFFC0u) == 0x4840u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_L, EA_CTRL, &loc)) return fault_op(cpu, op, op_pc);
        cpu->a[7] -= 4u;
        write32(cpu, cpu->a[7], loc.addr);
        return ctrl_time((uint8_t)(op & 0x3Fu), CTRL_PEA);
    }

    /* EXT.W / EXT.L */
    if ((op & 0xFFF8u) == 0x4880u) {
        uint8_t reg = (uint8_t)(op & 7u);
        uint16_t res = (uint16_t)(int16_t)(int8_t)(cpu->d[reg] & 0xFFu);
        cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | res;
        set_nz_vc0(cpu, res, SZ_W);
        return 4u;
    }
    if ((op & 0xFFF8u) == 0x48C0u) {
        uint8_t reg = (uint8_t)(op & 7u);
        uint32_t res = (uint32_t)(int32_t)(int16_t)(cpu->d[reg] & 0xFFFFu);
        cpu->d[reg] = res;
        set_nz_vc0(cpu, res, SZ_L);
        return 4u;
    }

    /* MOVEM */
    if ((op & 0xFB80u) == 0x4880u && (op & 0x0038u) != 0u) {
        bool to_reg = (op & 0x0400u) != 0u;
        m68k_size_t sz = (op & 0x0040u) ? SZ_L : SZ_W;
        uint16_t mask = fetch16(cpu);
        uint8_t ea = (uint8_t)(op & 0x3Fu);
        uint8_t mode = (uint8_t)((ea >> 3) & 7u);
        uint8_t reg = (uint8_t)(ea & 7u);
        uint32_t step = (uint32_t)sz;
        uint32_t count = 0u;

        if (!to_reg) {
            if (mode == 4u) {
                uint32_t orig_an = cpu->a[reg];
                uint32_t addr = orig_an;
                for (uint32_t i = 0u; i < 16u; i++) {
                    if ((mask & (1u << i)) == 0u) continue;
                    uint32_t r = 15u - i;
                    addr -= step;
                    uint32_t val = (r < 8u) ? cpu->d[r] : ((r - 8u == reg) ? orig_an : cpu->a[r - 8u]);
                    if (sz == SZ_W) write16(cpu, addr, (uint16_t)(val & 0xFFFFu));
                    else write32(cpu, addr, val);
                    count++;
                }
                cpu->a[reg] = addr;
            } else {
                ea_loc_t loc;
                if (!ea_resolve(cpu, ea, sz, EA_CTRL_ALT, &loc)) return fault_op(cpu, op, op_pc);
                uint32_t addr = loc.addr;
                for (uint32_t i = 0u; i < 16u; i++) {
                    if ((mask & (1u << i)) == 0u) continue;
                    uint32_t val = (i < 8u) ? cpu->d[i] : cpu->a[i - 8u];
                    if (sz == SZ_W) write16(cpu, addr, (uint16_t)(val & 0xFFFFu));
                    else write32(cpu, addr, val);
                    addr += step;
                    count++;
                }
            }
        } else {
            uint32_t allow = (mode == 3u) ? EA_ALLOW_POSTINC : EA_CTRL;
            ea_loc_t loc;
            if (!ea_resolve(cpu, ea, sz, allow, &loc)) return fault_op(cpu, op, op_pc);
            uint32_t addr = loc.addr;
            if (mode == 3u) {
                /* Undo initial single-element post-inc so loop advances cleanly */
                cpu->a[reg] -= step;
            }
            for (uint32_t i = 0u; i < 16u; i++) {
                if ((mask & (1u << i)) == 0u) continue;
                uint32_t val = (sz == SZ_W) ? sign_extend(read16(cpu, addr), SZ_W) : read32(cpu, addr);
                addr += step;
                if (i < 8u) cpu->d[i] = val;
                else cpu->a[i - 8u] = val;
                count++;
            }
            if (mode == 3u && (mask & (1u << (8u + reg))) == 0u) {
                cpu->a[reg] = addr;
            }
        }
        if (sz == SZ_L) refresh_skip(cpu, count * 8u);
        return ctrl_time(ea, to_reg ? CTRL_MOVEM_R : CTRL_MOVEM_M) +
               count * ((sz == SZ_L) ? 8u : 4u);
    }

    /* TST / TAS */
    if ((op & 0xFF00u) == 0x4A00u) {
        if ((op & 0x00C0u) == 0x00C0u) { /* TAS */
            ea_loc_t loc;
            if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_B, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
            uint8_t v = (uint8_t)ea_read(cpu, &loc, SZ_B);
            set_nz_vc0(cpu, v, SZ_B);
            ea_write(cpu, &loc, SZ_B, v | 0x80u);
            return (loc.kind == EA_DN) ? 4u : 10u + ea_time((uint8_t)(op & 0x3Fu), SZ_B);
        }
        m68k_size_t sz;
        if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t v = ea_read(cpu, &loc, sz);
        set_nz_vc0(cpu, v, sz);
        return 4u + ea_time((uint8_t)(op & 0x3Fu), sz);
    }

    /* TRAP / LINK / UNLK / MOVE USP / RESET / NOP / STOP / RTE / RTS / TRAPV / RTR */
    if ((op & 0xFFF0u) == 0x4E40u) {
        return raise_exception(cpu, (uint8_t)(32u + (op & 0x0Fu)), cpu->pc, 34u);
    }
    if ((op & 0xFFF8u) == 0x4E50u) { /* LINK */
        uint8_t reg = (uint8_t)(op & 7u);
        int16_t disp = (int16_t)fetch16(cpu);
        cpu->a[7] -= 4u;
        write32(cpu, cpu->a[7], cpu->a[reg]);
        cpu->a[reg] = cpu->a[7];
        cpu->a[7] += (uint32_t)(int32_t)disp;
        return 16u;
    }
    if ((op & 0xFFF8u) == 0x4E58u) { /* UNLK */
        uint8_t reg = (uint8_t)(op & 7u);
        cpu->a[7] = cpu->a[reg];
        cpu->a[reg] = read32(cpu, cpu->a[7]);
        cpu->a[7] += 4u;
        return 12u;
    }
    if ((op & 0xFFF0u) == 0x4E60u) { /* MOVE USP */
        if ((cpu->sr & SR_S) == 0u) return raise_exception(cpu, 8u, op_pc, 34u);
        uint8_t reg = (uint8_t)(op & 7u);
        if (op & 0x0008u) cpu->a[reg] = cpu->usp;
        else cpu->usp = cpu->a[reg];
        return 4u;
    }
    switch (op) {
    case 0x4E70u: /* RESET */
        if ((cpu->sr & SR_S) == 0u) return raise_exception(cpu, 8u, op_pc, 34u);
        return 132u;
    case 0x4E71u: /* NOP */
        return 4u;
    case 0x4E72u: /* STOP */
        if ((cpu->sr & SR_S) == 0u) return raise_exception(cpu, 8u, op_pc, 34u);
        set_sr(cpu, fetch16(cpu));
        cpu->stopped = true;
        return 4u;
    case 0x4E73u: { /* RTE */
        if ((cpu->sr & SR_S) == 0u) return raise_exception(cpu, 8u, op_pc, 34u);
        uint16_t new_sr = read16(cpu, cpu->a[7]);
        cpu->a[7] += 2u;
        uint32_t new_pc = read32(cpu, cpu->a[7]);
        cpu->a[7] += 4u;
        set_sr(cpu, new_sr);
        cpu->pc = new_pc;
        sr_written(cpu);
        return 20u;
    }
    case 0x4E75u: /* RTS */
        cpu->pc = read32(cpu, cpu->a[7]);
        cpu->a[7] += 4u;
        return 16u;
    case 0x4E76u: /* TRAPV */
        if (cpu->sr & SR_V) return raise_exception(cpu, 7u, cpu->pc, 34u);
        return 4u;
    case 0x4E77u: { /* RTR */
        uint16_t ccr = read16(cpu, cpu->a[7]) & SR_CCR_MASK;
        cpu->a[7] += 2u;
        cpu->pc = read32(cpu, cpu->a[7]);
        cpu->a[7] += 4u;
        set_sr(cpu, (uint16_t)((cpu->sr & (uint16_t)~SR_CCR_MASK) | ccr));
        return 20u;
    }
    default:
        break;
    }

    /* JSR / JMP */
    if ((op & 0xFFC0u) == 0x4E80u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_L, EA_CTRL, &loc)) return fault_op(cpu, op, op_pc);
        if (cpu->natives != NULL) {
            m68k_native_fn fn = m68k_native_at(cpu, loc.addr);
            if (fn != NULL) return native_call(cpu, fn, loc.addr, ctrl_time((uint8_t)(op & 0x3Fu), CTRL_JSR));
        }
        cpu->a[7] -= 4u;
        write32(cpu, cpu->a[7], cpu->pc);
        cpu->pc = loc.addr;
        return ctrl_time((uint8_t)(op & 0x3Fu), CTRL_JSR);
    }
    if ((op & 0xFFC0u) == 0x4EC0u) {
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_L, EA_CTRL, &loc)) return fault_op(cpu, op, op_pc);
        cpu->pc = loc.addr;
        return ctrl_time((uint8_t)(op & 0x3Fu), CTRL_JMP);
    }

    return fault_op(cpu, op, op_pc);
}

static uint32_t exec_group5(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    if ((op & 0x00C0u) == 0x00C0u) {
        uint8_t cc = (uint8_t)((op >> 8) & 0x0Fu);
        if ((op & 0x0038u) == 0x0008u) { /* DBcc */
            uint32_t base_pc = cpu->pc;
            int16_t disp = (int16_t)fetch16(cpu);
            if (!eval_cc(cpu, cc)) {
                uint8_t reg = (uint8_t)(op & 7u);
                uint16_t cnt = (uint16_t)((cpu->d[reg] & 0xFFFFu) - 1u);
                cpu->d[reg] = (cpu->d[reg] & 0xFFFF0000u) | cnt;
                if (cnt != 0xFFFFu) {
                    cpu->pc = base_pc + (uint32_t)(int32_t)disp;
                    return 10u;
                }
                return 14u;
            }
            return 12u;
        }
        /* Scc */
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_B, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
        bool cond = eval_cc(cpu, cc);
        ea_write(cpu, &loc, SZ_B, cond ? 0xFFu : 0x00u);
        if (loc.kind == EA_DN) return cond ? 6u : 4u;
        return 8u + ea_time((uint8_t)(op & 0x3Fu), SZ_B);
    }

    /* ADDQ / SUBQ */
    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    uint32_t imm = (op >> 9) & 7u;
    if (imm == 0u) imm = 8u;
    bool is_sub = (op & 0x0100u) != 0u;

    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_ALT, &loc)) return fault_op(cpu, op, op_pc);
    if (loc.kind == EA_AN) {
        if (is_sub) cpu->a[loc.reg] -= imm;
        else cpu->a[loc.reg] += imm;
        return 8u;
    }
    uint32_t dst = ea_read(cpu, &loc, sz);
    uint32_t res = is_sub ? alu_sub(cpu, dst, imm, sz, false, false, true)
                          : alu_add(cpu, dst, imm, sz, false, false, true);
    ea_write(cpu, &loc, sz, res);
    if (loc.kind == EA_DN) return (sz == SZ_L) ? 8u : 4u;
    return ((sz == SZ_L) ? 12u : 8u) + ea_time((uint8_t)(op & 0x3Fu), sz);
}

static uint32_t exec_group6(m68k_t *cpu, uint16_t op) {
    uint8_t cc = (uint8_t)((op >> 8) & 0x0Fu);
    uint32_t base_pc = cpu->pc;
    int32_t disp = (int8_t)(op & 0xFFu);
    bool word_disp = disp == 0;
    if (word_disp) {
        disp = (int16_t)fetch16(cpu);
    }
    if (cc == 1u) { /* BSR */
        if (cpu->natives != NULL) {
            m68k_native_fn fn = m68k_native_at(cpu, base_pc + (uint32_t)disp);
            if (fn != NULL) return native_call(cpu, fn, base_pc + (uint32_t)disp, 18u);
        }
        cpu->a[7] -= 4u;
        write32(cpu, cpu->a[7], cpu->pc);
        cpu->pc = base_pc + (uint32_t)disp;
        return 18u;
    }
    if (cc == 0u || eval_cc(cpu, cc)) {
        cpu->pc = base_pc + (uint32_t)disp;
        return 10u;
    }
    return word_disp ? 12u : 8u;
}

static uint32_t exec_group8(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    /* SBCD */
    if ((op & 0x01F0u) == 0x0100u) {
        uint8_t rx = (uint8_t)((op >> 9) & 7u);
        uint8_t ry = (uint8_t)(op & 7u);
        if (op & 0x0008u) {
            cpu->a[ry] -= (ry == 7u) ? 2u : 1u;
            uint8_t src = read8(cpu, cpu->a[ry]);
            cpu->a[rx] -= (rx == 7u) ? 2u : 1u;
            uint8_t dst = read8(cpu, cpu->a[rx]);
            uint8_t res = bcd_sub(cpu, dst, src);
            write8(cpu, cpu->a[rx], res);
            return 18u;
        }
        uint8_t res = bcd_sub(cpu, (uint8_t)(cpu->d[rx] & 0xFFu), (uint8_t)(cpu->d[ry] & 0xFFu));
        cpu->d[rx] = (cpu->d[rx] & 0xFFFFFF00u) | res;
        return 6u;
    }

    /* DIVU / DIVS */
    if ((op & 0x00C0u) == 0x00C0u) {
        bool is_signed = (op & 0x0100u) != 0u;
        uint8_t dn = (uint8_t)((op >> 9) & 7u);
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA, &loc)) return fault_op(cpu, op, op_pc);
        uint16_t raw_div = (uint16_t)ea_read(cpu, &loc, SZ_W);
        uint32_t ea_cyc = ea_time((uint8_t)(op & 0x3Fu), SZ_W);
        if (raw_div == 0u) {
            cpu->sr &= (uint16_t)~SR_C;
            return raise_exception(cpu, 5u, cpu->pc, 38u + ea_cyc);
        }
        if (!is_signed) {
            uint32_t dividend = cpu->d[dn];
            uint32_t div_cyc = divu_time(dividend, raw_div);
            uint32_t cyc = div_cyc + ea_cyc;
            uint32_t q = dividend / raw_div;
            uint32_t r = dividend % raw_div;
            if (q <= 0xFFFFu) refresh_skip(cpu, div_cyc);
            if (q > 0xFFFFu) {
                cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~SR_C) | SR_V);
                return cyc;
            }
            cpu->d[dn] = ((r & 0xFFFFu) << 16) | (q & 0xFFFFu);
            set_nz_vc0(cpu, q, SZ_W);
            return cyc;
        } else {
            int32_t dividend = (int32_t)cpu->d[dn];
            int16_t div16 = (int16_t)raw_div;
            uint32_t div_cyc = divs_time(dividend, div16);
            uint32_t cyc = div_cyc + ea_cyc;
            refresh_skip(cpu, div_cyc);
            if (dividend == INT32_MIN && div16 == -1) {
                cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~SR_C) | SR_V);
                return cyc;
            }
            int32_t q = dividend / div16;
            int32_t r = dividend % div16;
            if (q < -32768 || q > 32767) {
                cpu->sr = (uint16_t)((cpu->sr & (uint16_t)~SR_C) | SR_V);
                return cyc;
            }
            uint16_t q16 = (uint16_t)(int16_t)q;
            uint16_t r16 = (uint16_t)(int16_t)r;
            cpu->d[dn] = ((uint32_t)r16 << 16) | q16;
            set_nz_vc0(cpu, q16, SZ_W);
            return cyc;
        }
    }

    /* OR */
    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    uint8_t dn = (uint8_t)((op >> 9) & 7u);
    bool to_ea = (op & 0x0100u) != 0u;
    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, to_ea ? EA_MEM_ALT : EA_DATA, &loc)) {
        return fault_op(cpu, op, op_pc);
    }
    uint32_t res = ea_read(cpu, &loc, sz) | (cpu->d[dn] & size_mask(sz));
    if (to_ea) {
        ea_write(cpu, &loc, sz, res);
    } else {
        ea_loc_t dloc = { .kind = EA_DN, .reg = dn, .addr = 0u, .imm = 0u };
        ea_write(cpu, &dloc, sz, res);
    }
    set_nz_vc0(cpu, res, sz);
    return logic_time((uint8_t)(op & 0x3Fu), sz, to_ea);
}

static uint32_t exec_add_sub(m68k_t *cpu, uint16_t op, uint32_t op_pc, bool is_add) {
    uint8_t reg = (uint8_t)((op >> 9) & 7u);
    uint8_t opmode = (uint8_t)((op >> 6) & 7u);

    /* ADDA / SUBA */
    if (opmode == 3u || opmode == 7u) {
        m68k_size_t sz = (opmode == 3u) ? SZ_W : SZ_L;
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_ALL, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t src = ea_read(cpu, &loc, sz);
        if (sz == SZ_W) src = sign_extend(src, SZ_W);
        if (is_add) cpu->a[reg] += src;
        else cpu->a[reg] -= src;
        uint8_t ea = (uint8_t)(op & 0x3Fu);
        return ((sz == SZ_W) ? 8u : alu_long_to_reg_base(ea)) + ea_time(ea, sz);
    }

    /* ADDX / SUBX */
    if ((op & 0x0130u) == 0x0100u) {
        m68k_size_t sz;
        if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
        uint8_t ry = (uint8_t)(op & 7u);
        if (op & 0x0008u) {
            uint32_t step_y = (sz == SZ_B && ry == 7u) ? 2u : (uint32_t)sz;
            uint32_t step_x = (sz == SZ_B && reg == 7u) ? 2u : (uint32_t)sz;
            cpu->a[ry] -= step_y;
            ea_loc_t sloc = { .kind = EA_MEM, .reg = 0u, .addr = cpu->a[ry], .imm = 0u };
            uint32_t src = ea_read(cpu, &sloc, sz);
            cpu->a[reg] -= step_x;
            ea_loc_t dloc = { .kind = EA_MEM, .reg = 0u, .addr = cpu->a[reg], .imm = 0u };
            uint32_t dst = ea_read(cpu, &dloc, sz);
            uint32_t res = is_add ? alu_add(cpu, dst, src, sz, true, true, true)
                                  : alu_sub(cpu, dst, src, sz, true, true, true);
            ea_write(cpu, &dloc, sz, res);
            return (sz == SZ_L) ? 30u : 18u;
        }
        uint32_t src = cpu->d[ry];
        uint32_t dst = cpu->d[reg];
        uint32_t res = is_add ? alu_add(cpu, dst, src, sz, true, true, true)
                              : alu_sub(cpu, dst, src, sz, true, true, true);
        ea_loc_t dloc = { .kind = EA_DN, .reg = reg, .addr = 0u, .imm = 0u };
        ea_write(cpu, &dloc, sz, res);
        return (sz == SZ_L) ? 8u : 4u;
    }

    /* ADD / SUB */
    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    bool to_ea = (op & 0x0100u) != 0u;
    uint32_t allow = to_ea ? EA_MEM_ALT : EA_ALL;
    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, allow, &loc)) return fault_op(cpu, op, op_pc);
    uint32_t ea_val = ea_read(cpu, &loc, sz);
    uint32_t dn_val = cpu->d[reg];
    if (to_ea) {
        uint32_t res = is_add ? alu_add(cpu, ea_val, dn_val, sz, false, false, true)
                              : alu_sub(cpu, ea_val, dn_val, sz, false, false, true);
        ea_write(cpu, &loc, sz, res);
    } else {
        uint32_t res = is_add ? alu_add(cpu, dn_val, ea_val, sz, false, false, true)
                              : alu_sub(cpu, dn_val, ea_val, sz, false, false, true);
        ea_loc_t dloc = { .kind = EA_DN, .reg = reg, .addr = 0u, .imm = 0u };
        ea_write(cpu, &dloc, sz, res);
    }
    return logic_time((uint8_t)(op & 0x3Fu), sz, to_ea);
}

static uint32_t exec_groupB(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    uint8_t reg = (uint8_t)((op >> 9) & 7u);
    uint8_t opmode = (uint8_t)((op >> 6) & 7u);

    /* CMPA */
    if (opmode == 3u || opmode == 7u) {
        m68k_size_t sz = (opmode == 3u) ? SZ_W : SZ_L;
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_ALL, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t src = ea_read(cpu, &loc, sz);
        if (sz == SZ_W) src = sign_extend(src, SZ_W);
        (void)alu_sub(cpu, cpu->a[reg], src, SZ_L, false, false, false);
        return 6u + ea_time((uint8_t)(op & 0x3Fu), sz);
    }

    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);

    if ((op & 0x0100u) == 0u) { /* CMP */
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_ALL, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t src = ea_read(cpu, &loc, sz);
        (void)alu_sub(cpu, cpu->d[reg], src, sz, false, false, false);
        return ((sz == SZ_L) ? 6u : 4u) + ea_time((uint8_t)(op & 0x3Fu), sz);
    }

    /* CMPM */
    if ((op & 0x0038u) == 0x0008u) {
        uint8_t ry = (uint8_t)(op & 7u);
        uint32_t step_y = (sz == SZ_B && ry == 7u) ? 2u : (uint32_t)sz;
        uint32_t step_x = (sz == SZ_B && reg == 7u) ? 2u : (uint32_t)sz;
        ea_loc_t sloc = { .kind = EA_MEM, .reg = 0u, .addr = cpu->a[ry], .imm = 0u };
        cpu->a[ry] += step_y;
        uint32_t src = ea_read(cpu, &sloc, sz);
        ea_loc_t dloc = { .kind = EA_MEM, .reg = 0u, .addr = cpu->a[reg], .imm = 0u };
        cpu->a[reg] += step_x;
        uint32_t dst = ea_read(cpu, &dloc, sz);
        (void)alu_sub(cpu, dst, src, sz, false, false, false);
        return (sz == SZ_L) ? 20u : 12u;
    }

    /* EOR */
    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, EA_DATA_ALT, &loc)) return fault_op(cpu, op, op_pc);
    uint32_t res = ea_read(cpu, &loc, sz) ^ (cpu->d[reg] & size_mask(sz));
    ea_write(cpu, &loc, sz, res);
    set_nz_vc0(cpu, res, sz);
    if (loc.kind == EA_DN) return (sz == SZ_L) ? 8u : 4u;
    return ((sz == SZ_L) ? 12u : 8u) + ea_time((uint8_t)(op & 0x3Fu), sz);
}

static uint32_t exec_groupC(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    /* ABCD */
    if ((op & 0x01F0u) == 0x0100u) {
        uint8_t rx = (uint8_t)((op >> 9) & 7u);
        uint8_t ry = (uint8_t)(op & 7u);
        if (op & 0x0008u) {
            cpu->a[ry] -= (ry == 7u) ? 2u : 1u;
            uint8_t src = read8(cpu, cpu->a[ry]);
            cpu->a[rx] -= (rx == 7u) ? 2u : 1u;
            uint8_t dst = read8(cpu, cpu->a[rx]);
            uint8_t res = bcd_add(cpu, dst, src);
            write8(cpu, cpu->a[rx], res);
            return 18u;
        }
        uint8_t res = bcd_add(cpu, (uint8_t)(cpu->d[rx] & 0xFFu), (uint8_t)(cpu->d[ry] & 0xFFu));
        cpu->d[rx] = (cpu->d[rx] & 0xFFFFFF00u) | res;
        return 6u;
    }

    /* MULU / MULS */
    if ((op & 0x00C0u) == 0x00C0u) {
        bool is_signed = (op & 0x0100u) != 0u;
        uint8_t dn = (uint8_t)((op >> 9) & 7u);
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_DATA, &loc)) return fault_op(cpu, op, op_pc);
        uint16_t src = (uint16_t)ea_read(cpu, &loc, SZ_W);
        uint32_t res;
        if (is_signed) {
            int32_t sres = (int32_t)(int16_t)(cpu->d[dn] & 0xFFFFu) * (int32_t)(int16_t)src;
            res = (uint32_t)sres;
        } else {
            res = (cpu->d[dn] & 0xFFFFu) * (uint32_t)src;
        }
        cpu->d[dn] = res;
        set_nz_vc0(cpu, res, SZ_L);
        return mul_time(src, is_signed) + ea_time((uint8_t)(op & 0x3Fu), SZ_W);
    }

    /* EXG */
    if ((op & 0x01F8u) == 0x0140u) {
        uint8_t rx = (uint8_t)((op >> 9) & 7u);
        uint8_t ry = (uint8_t)(op & 7u);
        uint32_t tmp = cpu->d[rx];
        cpu->d[rx] = cpu->d[ry];
        cpu->d[ry] = tmp;
        return 6u;
    }
    if ((op & 0x01F8u) == 0x0148u) {
        uint8_t rx = (uint8_t)((op >> 9) & 7u);
        uint8_t ry = (uint8_t)(op & 7u);
        uint32_t tmp = cpu->a[rx];
        cpu->a[rx] = cpu->a[ry];
        cpu->a[ry] = tmp;
        return 6u;
    }
    if ((op & 0x01F8u) == 0x0188u) {
        uint8_t rx = (uint8_t)((op >> 9) & 7u);
        uint8_t ry = (uint8_t)(op & 7u);
        uint32_t tmp = cpu->d[rx];
        cpu->d[rx] = cpu->a[ry];
        cpu->a[ry] = tmp;
        return 6u;
    }

    /* AND */
    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    uint8_t dn = (uint8_t)((op >> 9) & 7u);
    bool to_ea = (op & 0x0100u) != 0u;
    ea_loc_t loc;
    if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), sz, to_ea ? EA_MEM_ALT : EA_DATA, &loc)) {
        return fault_op(cpu, op, op_pc);
    }
    uint32_t res = ea_read(cpu, &loc, sz) & (cpu->d[dn] & size_mask(sz));
    if (to_ea) {
        ea_write(cpu, &loc, sz, res);
    } else {
        ea_loc_t dloc = { .kind = EA_DN, .reg = dn, .addr = 0u, .imm = 0u };
        ea_write(cpu, &dloc, sz, res);
    }
    set_nz_vc0(cpu, res, sz);
    return logic_time((uint8_t)(op & 0x3Fu), sz, to_ea);
}

static uint32_t exec_groupE(m68k_t *cpu, uint16_t op, uint32_t op_pc) {
    if ((op & 0x00C0u) == 0x00C0u) {
        if ((op & 0x0800u) != 0u) return fault_op(cpu, op, op_pc);
        uint8_t type = (uint8_t)((op >> 9) & 3u);
        bool left = (op & 0x0100u) != 0u;
        ea_loc_t loc;
        if (!ea_resolve(cpu, (uint8_t)(op & 0x3Fu), SZ_W, EA_MEM_ALT, &loc)) return fault_op(cpu, op, op_pc);
        uint32_t val = ea_read(cpu, &loc, SZ_W);
        uint32_t res = do_shift(cpu, type, left, SZ_W, val, 1u);
        ea_write(cpu, &loc, SZ_W, res);
        return 8u + ea_time((uint8_t)(op & 0x3Fu), SZ_W);
    }

    m68k_size_t sz;
    if (!decode_sz2((uint8_t)(op >> 6), &sz)) return fault_op(cpu, op, op_pc);
    uint8_t type = (uint8_t)((op >> 3) & 3u);
    bool left = (op & 0x0100u) != 0u;
    uint8_t reg = (uint8_t)(op & 7u);
    uint32_t count;
    if (op & 0x0020u) {
        count = cpu->d[(op >> 9) & 7u] & 63u;
        if (count != 0u) refresh_skip(cpu, 2u * count);
    } else {
        count = (op >> 9) & 7u;
        if (count == 0u) count = 8u;
    }
    ea_loc_t dloc = { .kind = EA_DN, .reg = reg, .addr = 0u, .imm = 0u };
    uint32_t val = ea_read(cpu, &dloc, sz);
    uint32_t res = do_shift(cpu, type, left, sz, val, count);
    ea_write(cpu, &dloc, sz, res);
    return ((sz == SZ_L) ? 8u : 6u) + 2u * count;
}

void m68k_init(m68k_t *cpu, const m68k_bus_t *bus) {
    memset(cpu, 0, sizeof(*cpu));
    if (bus != NULL) {
        cpu->bus = *bus;
    }
}

void m68k_reset(m68k_t *cpu) {
    m68k_bus_t saved_bus = cpu->bus;
    m68k_aot_run_fn saved_aot = cpu->aot_run;
    uint32_t saved_refresh_period = cpu->refresh_period;
    uint32_t saved_subcycle_units = cpu->subcycle_units;
    bool saved_irq_on_run_only = cpu->irq_on_run_only;
    uint8_t saved_timing = cpu->timing;
    const uint32_t *saved_test_points = cpu->test_points;
    uint32_t saved_test_point_count = cpu->test_point_count;
    const m68k_native_entry_t *saved_natives = cpu->natives;
    uint32_t saved_native_count = cpu->native_count;
    memset(cpu, 0, sizeof(*cpu));
    cpu->natives = saved_natives;
    cpu->native_count = saved_native_count;
    cpu->timing = saved_timing;
    cpu->test_points = saved_test_points;
    cpu->test_point_count = saved_test_point_count;
    cpu->irq_on_run_only = saved_irq_on_run_only;
    cpu->bus = saved_bus;
    cpu->aot_run = saved_aot;
    cpu->refresh_period = saved_refresh_period;
    cpu->subcycle_units = saved_subcycle_units;
    cpu->refresh_adjusted_at = UINT64_MAX;
    cpu->sr = 0x2700u;
    cpu->ssp = read32(cpu, 0u);
    cpu->a[7] = cpu->ssp;
    cpu->pc = read32(cpu, 4u);
}

void m68k_set_irq(m68k_t *cpu, uint8_t level) {
    cpu->irq_level = (uint8_t)(level & 7u);
    if (M68K_TIMING_OF(cpu) == M68K_TIMING_TRANSFER && cpu->irq_event == IRQ_EVENT_DELAY) {
        /*
         * A delayed request waiting for a test point raises the level the
         * device raises then, not the one it asked for (EXP-0035).
         */
        cpu->irq_delay_level = cpu->irq_level;
    }
}

void m68k_set_aot(m68k_t *cpu, m68k_aot_run_fn fn) {
    cpu->aot_run = fn;
}

void m68k_set_timing(m68k_t *cpu, m68k_timing_t mode) {
#ifdef MDRT_TIMING
    if (mode != (m68k_timing_t)(MDRT_TIMING)) {
        cpu->faulted = true; /* this build runs only its compiled mode */
        return;
    }
#endif
    cpu->timing = (uint8_t)mode;
    if (mode != M68K_TIMING_EXACT) {
        cpu->refresh_period = 0u;
    }
    cpu->bulk_base = m68k_now(cpu);
    cpu->bulk_carry = 0u;
    cpu->between_test_points = false;
}

uint32_t m68k_bulk_settle(m68k_t *cpu, uint64_t now) {
    uint64_t elapsed = now - cpu->bulk_base + cpu->bulk_carry;
    uint32_t delay = 2u * (uint32_t)(elapsed / M68K_BULK_PERIOD);
    cpu->bulk_carry = (uint32_t)(elapsed % M68K_BULK_PERIOD);
    cpu->bulk_base = now + delay;
    cpu->delay_cycles_total += delay;
    return delay;
}

uint32_t m68k_bulk_budget(const m68k_t *cpu, uint32_t remaining) {
    const uint32_t c = cpu->bulk_carry;
    /* f(n) is the settled time after n instruction cycles; it never decreases. */
#define BULK_SETTLED(n) ((uint64_t)(n) + 2u * (((uint64_t)(n) + c) / M68K_BULK_PERIOD))
    /* Start near remaining * PERIOD / (PERIOD + 2), in 32 bits (EXP-0035). */
    uint32_t n = remaining - remaining / ((M68K_BULK_PERIOD + 2u) / 2u);
    while (BULK_SETTLED(n) < remaining) {
        n++;
    }
    while (n > 0u && BULK_SETTLED(n - 1u) >= remaining) {
        n--;
    }
#undef BULK_SETTLED
    return n;
}

/*
 * Charge the delay owed up to the current time. The current time includes
 * io_cycles, where a halt can be pending, so a settle is never behind
 * bulk_base, which the halt has moved on.
 */
static inline uint32_t bulk_settle_now(m68k_t *cpu) {
    uint32_t delay = m68k_bulk_settle(cpu, m68k_now(cpu));
    cpu->cycles += delay;
    return delay;
}

/* Time the CPU spends halted or stopped earns no bulk delay. */
static inline void bulk_skip(m68k_t *cpu, uint64_t span) {
    if (M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT) {
        cpu->bulk_base += span;
    }
}

bool m68k_is_test_point(uint16_t op) {
    if ((op & 0xF000u) == 0x6000u) {
        return true; /* Bcc, BRA, BSR */
    }
    if ((op & 0xF0F8u) == 0x50C8u) {
        return true; /* DBcc */
    }
    if ((op & 0xFF80u) == 0x4E80u) {
        return true; /* JSR, JMP */
    }
    if ((op & 0xFFF0u) == 0x4E40u) {
        return true; /* TRAP */
    }
    switch (op) {
    case 0x4E72u: /* STOP */
    case 0x4E73u: /* RTE */
    case 0x4E75u: /* RTS */
    case 0x4E77u: /* RTR */
    case 0x007Cu: /* ORI to SR */
    case 0x027Cu: /* ANDI to SR */
    case 0x0A7Cu: /* EORI to SR */
        return true;
    default:
        return (op & 0xFFC0u) == 0x46C0u; /* MOVE to SR */
    }
}

void m68k_set_test_points(m68k_t *cpu, const uint32_t *points, uint32_t count) {
    cpu->test_points = points;
    cpu->test_point_count = points != NULL ? count : 0u;
}

void m68k_set_natives(m68k_t *cpu, const m68k_native_entry_t *table, uint32_t count) {
    cpu->natives = (table != NULL && count != 0u) ? table : NULL;
    cpu->native_count = cpu->natives != NULL ? count : 0u;
}

/* Transfer mode: whether the boundary before the instruction at the PC is listed. */
static bool at_static_test_point(const m68k_t *cpu) {
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    uint32_t lo = 0u;
    uint32_t hi = cpu->test_point_count;
    while (lo < hi) {
        const uint32_t mid = lo + (hi - lo) / 2u;
        if (cpu->test_points[mid] < pc) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return lo < cpu->test_point_count && cpu->test_points[lo] == pc;
}

/*
 * Transfer mode between test points: the run cannot end yet, and bus
 * requests and unmasked interrupts wait for the next test point.
 */
static inline bool held_to_test_point(const m68k_t *cpu) {
    return M68K_TIMING_OF(cpu) == M68K_TIMING_TRANSFER && cpu->between_test_points;
}

static inline bool m68k_irq_ready(const m68k_t *cpu) {
    uint8_t mask = (uint8_t)((cpu->sr >> 8) & 7u);
    return cpu->irq_level != 0u && (cpu->irq_level == 7u || cpu->irq_level > mask);
}

/* A `TST <abs WRAM>; BNE.S/BEQ.S` poll at `pc`, or false. */
typedef struct {
    m68k_size_t sz;
    uint32_t len1;
    uint32_t target;
    uint16_t op1;
    uint16_t op2;
} idle_poll_t;

static bool idle_poll_at(const m68k_t *cpu, uint32_t pc, idle_poll_t *poll) {
    if ((pc & 1u) != 0u || (pc + 6u) > cpu->bus.fast_rom_size) {
        return false;
    }
    poll->op1 = fast_be_read16(cpu->bus.fast_rom + pc);
    switch (poll->op1) {
    case 0x4A38u: poll->sz = SZ_B; poll->len1 = 4u; break;
    case 0x4A78u: poll->sz = SZ_W; poll->len1 = 4u; break;
    case 0x4AB8u: poll->sz = SZ_L; poll->len1 = 4u; break;
    case 0x4A39u: poll->sz = SZ_B; poll->len1 = 6u; break;
    case 0x4A79u: poll->sz = SZ_W; poll->len1 = 6u; break;
    case 0x4AB9u: poll->sz = SZ_L; poll->len1 = 6u; break;
    default: return false;
    }
    if ((pc + poll->len1 + 2u) > cpu->bus.fast_rom_size) {
        return false;
    }
    if (poll->len1 == 4u) {
        int16_t w = (int16_t)fast_be_read16(cpu->bus.fast_rom + pc + 2u);
        poll->target = (uint32_t)(int32_t)w & 0x00FFFFFFu;
    } else {
        uint32_t hi = fast_be_read16(cpu->bus.fast_rom + pc + 2u);
        uint32_t lo = fast_be_read16(cpu->bus.fast_rom + pc + 4u);
        poll->target = ((hi << 16) | lo) & 0x00FFFFFFu;
    }
    if (poll->target < 0xE00000u) {
        return false;
    }
    poll->op2 = fast_be_read16(cpu->bus.fast_rom + pc + poll->len1);
    if ((poll->op2 & 0xFE00u) != 0x6600u) {
        return false;
    }
    int8_t disp8 = (int8_t)(poll->op2 & 0xFFu);
    return disp8 != 0 && (int32_t)disp8 == -(int32_t)(poll->len1 + 2u);
}

bool m68k_at_idle_poll(const m68k_t *cpu) {
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    idle_poll_t poll;
    if (cpu->bus.fast_rom == NULL) return false;
    return idle_poll_at(cpu, pc, &poll) ||
           (pc >= 4u && idle_poll_at(cpu, pc - 4u, &poll) && poll.len1 == 4u) ||
           (pc >= 6u && idle_poll_at(cpu, pc - 6u, &poll) && poll.len1 == 6u);
}

bool m68k_idle_poll_done(const m68k_t *cpu) {
    const uint32_t pc = cpu->pc & 0x00FFFFFFu;
    idle_poll_t poll;
    if (cpu->bus.fast_rom == NULL || cpu->bus.fast_wram == NULL) return false;
    if (!idle_poll_at(cpu, pc, &poll) &&
        !(pc >= 4u && idle_poll_at(cpu, pc - 4u, &poll) && poll.len1 == 4u) &&
        !(pc >= 6u && idle_poll_at(cpu, pc - 6u, &poll) && poll.len1 == 6u)) {
        return false;
    }
    const uint32_t bytes = poll.sz == SZ_B ? 1u : poll.sz == SZ_W ? 2u : 4u;
    uint8_t value = 0u;
    for (uint32_t i = 0u; i < bytes; i++) {
        value |= cpu->bus.fast_wram[(poll.target + i) & 0xFFFFu];
    }
    const bool loops_on_zero = (poll.op2 & 0xFF00u) == 0x6700u;
    return loops_on_zero != (value == 0u);
}

/*
 * remaining is the settled time left in the run; in a relaxed mode the
 * instruction-cycle budget is computed from it only once a poll is found.
 */
static uint32_t try_idle_spin_skip(m68k_t *cpu, uint32_t remaining) {
#ifdef MDRT_TRACE_HOOK
    (void)remaining;
    return 0u; /* Trace every instruction. */
#endif
    if (remaining <= 8u || cpu->bus.fast_rom == NULL || cpu->bus.fast_wram == NULL) {
        return 0u;
    }

    /* Start at the TST, or at the branch when a run ended between the two. */
    uint32_t pc = cpu->pc & 0x00FFFFFFu;
    idle_poll_t poll;
    uint32_t next;
    /*
     * This runs before every interpreted instruction, so reject other code
     * with one read: the instruction here must be the poll's TST (0x4Axx)
     * or its short BNE/BEQ (0x66xx, 0x67xx) (EXP-0025).
     */
    if ((pc & 1u) != 0u || (pc + 2u) > cpu->bus.fast_rom_size) {
        return 0u;
    }
    const uint16_t first_op = fast_be_read16(cpu->bus.fast_rom + pc);
    if ((first_op & 0xFF00u) != 0x4A00u && (first_op & 0xFE00u) != 0x6600u) {
        return 0u;
    }
    if (idle_poll_at(cpu, pc, &poll)) {
        next = 0u;
    } else if (pc >= 4u && idle_poll_at(cpu, pc - 4u, &poll) && poll.len1 == 4u) {
        pc -= 4u;
        next = 1u;
    } else if (pc >= 6u && idle_poll_at(cpu, pc - 6u, &poll) && poll.len1 == 6u) {
        pc -= 6u;
        next = 1u;
    } else {
        return 0u;
    }

    uint32_t val;
    if (poll.sz == SZ_B) {
        val = cpu->bus.fast_wram[poll.target & 0xFFFFu];
    } else if (poll.sz == SZ_W) {
        uint32_t off = poll.target & 0xFFFFu;
        if (off != 0xFFFFu) {
            val = fast_be_read16(cpu->bus.fast_wram + off);
        } else {
            val = ((uint32_t)cpu->bus.fast_wram[0xFFFFu] << 8) | cpu->bus.fast_wram[0];
        }
    } else {
        val = read32(cpu, poll.target);
    }

    bool is_beq = (poll.op2 & 0xFF00u) == 0x6700u;
    bool taken = is_beq ? (val == 0u) : (val != 0u);
    if (!taken) {
        return 0u;
    }
    if (M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT) {
        remaining = m68k_bulk_budget(cpu, remaining);
        if (remaining <= 8u) {
            return 0u;
        }
    }

    set_nz_vc0(cpu, val, poll.sz);

    /*
     * Alternate TST <abs> and a taken BNE.S/BEQ.S (10 cycles) until the budget
     * is reached, applying bus refresh delays exactly as m68k_step would.
     * Whole iterations with no refresh and no budget end between them advance
     * in one step. No memory changes while the CPU spins.
     */
    const uint32_t cost[2] = { 4u + ea_time((uint8_t)(poll.op1 & 0x3Fu), poll.sz), 10u };
    const uint32_t iter = cost[0] + cost[1];
    const bool refresh = cpu->refresh_period != 0u;
    int32_t until_refresh = INT32_MAX;
    if (refresh) {
        until_refresh = (cpu->refresh_at > cpu->cycles)
            ? (int32_t)(uint32_t)(cpu->refresh_at - cpu->cycles) : 0;
    }
    uint32_t total_cyc = 0u;
    uint32_t insns = 0u;
    uint32_t delays = 0u;
    while (total_cyc < remaining) {
        if (next == 0u) {
            /* Iterations whose TST and branch both start before limit. */
            int32_t limit = (int32_t)remaining < until_refresh ? (int32_t)remaining : until_refresh;
            int32_t room = limit - (int32_t)total_cyc - (int32_t)cost[0];
            if (room > 0) {
                uint32_t k = (uint32_t)(room - 1) / iter + 1u;
                total_cyc += k * iter;
                insns += 2u * k;
                continue;
            }
        }
        uint32_t c = cost[next];
        if (refresh && (int32_t)total_cyc >= until_refresh) {
            /*
             * A refresh is due at instruction `next`. From here the gap to the
             * next refresh depends only on which instruction takes it, so the
             * pattern repeats with period 1 or 2: skip whole repeats that end
             * by the budget, then take this refresh normally.
             */
            uint32_t gap[2];
            uint32_t gap_insns[2];
            uint32_t follow[2];
            for (uint32_t st = 0u; st < 2u; st++) {
                uint32_t t = cost[st] + 2u;
                uint32_t n = 1u;
                uint32_t at = st ^ 1u;
                while (t < cpu->refresh_period) {
                    t += cost[at];
                    n++;
                    at ^= 1u;
                }
                gap[st] = t;
                gap_insns[st] = n;
                follow[st] = at;
            }
            uint32_t cycle_t = gap[next];
            uint32_t cycle_i = gap_insns[next];
            if (follow[next] != next) {
                cycle_t += gap[follow[next]];
                cycle_i += gap_insns[follow[next]];
            }
            uint32_t repeats = (remaining - total_cyc) / cycle_t;
            if (repeats > 0u && follow[follow[next]] == next) {
                total_cyc += repeats * cycle_t;
                insns += repeats * cycle_i;
                delays += repeats * ((follow[next] != next) ? 2u : 1u);
                /*
                 * The refresh stays due; recheck the budget before taking it.
                 * The deadline is the one the last skipped refresh set.
                 */
                const uint32_t last_gap =
                    (follow[next] == next) ? gap[next] : gap[follow[next]];
                until_refresh = (int32_t)(total_cyc - last_gap + cpu->refresh_period);
                continue;
            }
            until_refresh = (int32_t)(total_cyc + cpu->refresh_period);
            c += 2u;
            delays++;
        }
        total_cyc += c;
        insns++;
        next ^= 1u;
    }
    cpu->pc = (next != 0u) ? pc + poll.len1 : pc;
    if (refresh) {
        cpu->refresh_at = cpu->cycles + (uint32_t)until_refresh;
    }

    cpu->cycles += total_cyc;
    cpu->instructions += insns;
    cpu->delay_cycles_total += 2u * delays;
    cpu->insn_cycles_total += total_cyc - 2u * delays;
    cpu->idle_skips_total++;
    /* Stopped after the TST, the loop's branch is still to come. */
    cpu->between_test_points = next != 0u;
    return total_cyc;
}

/*
 * Enter the autovectored interrupt handler. The acknowledge takes 44 cycles
 * plus any wait the bus reports for an acknowledge at absolute cycle `at`.
 */
static uint32_t take_irq(m68k_t *cpu, uint64_t at) {
    cpu->stopped = false;
    /* Exception processing writes SR, as TRAP does: a test point. */
    cpu->between_test_points = false;
    uint16_t old_sr = cpu->sr;
    uint8_t level = cpu->irq_level;
    set_sr(cpu, (uint16_t)((old_sr & 0xF8FFu) | SR_S | ((uint16_t)level << 8)));
    cpu->a[7] -= 4u;
    write32(cpu, cpu->a[7], cpu->pc);
    cpu->a[7] -= 2u;
    write16(cpu, cpu->a[7], old_sr);
    uint32_t cyc = 44u;
    if (cpu->bus.irq_wait != NULL) {
        cyc += cpu->bus.irq_wait(cpu->bus.bus_ctx, at);
    }
    if (cpu->bus.irq_ack != NULL) {
        cpu->bus.irq_ack(cpu->bus.bus_ctx, level);
    } else {
        cpu->irq_level = 0u;
    }
    cpu->pc = read32(cpu, (uint32_t)(24u + level) * 4u);
    cpu->cycles += cyc;
    cpu->insn_cycles_total += cyc;
    return cyc;
}

static uint32_t exec_one(m68k_t *cpu, bool refresh_check);
#ifdef MDRT_STEP_HIST
/*
 * Host builds only (EXP-0071): interpreted instruction starts by PC below
 * $400000. [0]: the run loop found no translated block; [1]: held to the
 * next test point; [2]: inside a native routine's call into 68000 code.
 */
uint32_t mdrt_step_hist[3][0x200000];
/* EXP-0100: counting only while set (run_mdrt sets it per frame). */
bool mdrt_step_hist_on = true;
#define STEP_HIST(kind, pc_) \
    do { \
        const uint32_t step_hist_pc_ = (pc_); \
        if (mdrt_step_hist_on && step_hist_pc_ < 0x400000u) mdrt_step_hist[kind][step_hist_pc_ >> 1]++; \
    } while (0)
#else
#define STEP_HIST(kind, pc_) ((void)0)
#endif

static inline bool irq_level_taken(uint8_t level, uint16_t sr) {
    uint8_t mask = (uint8_t)((sr >> 8) & 7u);
    return level != 0u && (level == 7u || level > mask);
}

/* Transfer mode: note a bus request for interrupt level `level` (see m68k_t). */
static inline void note_irq_request(m68k_t *cpu, uint8_t level) {
    if (M68K_TIMING_OF(cpu) == M68K_TIMING_TRANSFER) {
        cpu->irq_request_noted = true;
        cpu->irq_request_insns = cpu->instructions + cpu->aot_insn_index;
        cpu->irq_would_take = irq_level_taken(level, cpu->sr);
    }
}

void m68k_irq_check_now(m68k_t *cpu) {
    if (cpu->irq_on_run_only && cpu->irq_event == IRQ_EVENT_NONE) {
        cpu->irq_event = IRQ_EVENT_CHECK;
        cpu->irq_event_at = m68k_now(cpu);
        note_irq_request(cpu, cpu->irq_level);
    }
}

void m68k_set_irq_delayed(m68k_t *cpu, uint8_t level) {
    if (!cpu->irq_on_run_only) {
        cpu->irq_level = (uint8_t)(level & 7u);
        return;
    }
    if (cpu->irq_in_delay || cpu->io_long_move) {
        cpu->irq_level = (uint8_t)(level & 7u);
        cpu->irq_event = IRQ_EVENT_CHECK;
        cpu->irq_event_at = m68k_now(cpu);
        if (!cpu->irq_in_delay) note_irq_request(cpu, cpu->irq_level);
        return;
    }
    cpu->irq_event = IRQ_EVENT_DELAY;
    cpu->irq_delay_level = (uint8_t)(level & 7u);
    note_irq_request(cpu, cpu->irq_delay_level);
}

void m68k_service_irq_event(m68k_t *cpu) {
    /*
     * Transfer mode: whether a noted request that waited would have taken
     * an interrupt after its own instruction. The instructions run since it
     * was raised include its own; when the one after it is this test point,
     * a delayed request samples against the mask this test point left.
     */
    bool would_take = false;
    bool taken = false;
    if (cpu->irq_request_noted) {
        const uint64_t since = cpu->instructions - cpu->irq_request_insns;
        cpu->irq_request_noted = false;
        if (since == 2u && cpu->irq_event == IRQ_EVENT_DELAY) {
            would_take = irq_level_taken(cpu->irq_delay_level, cpu->sr);
        } else {
            would_take = since > 1u && cpu->irq_would_take;
        }
    }
    while (cpu->irq_event != IRQ_EVENT_NONE && !cpu->faulted) {
        uint8_t ev = cpu->irq_event;
        cpu->irq_event = IRQ_EVENT_NONE;
        if (ev == IRQ_EVENT_CHECK) {
            if (m68k_irq_ready(cpu)) {
                /*
                 * Exact mode acknowledges at the request's time; the relaxed
                 * modes at the settled time of the boundary serving it.
                 */
                (void)take_irq(cpu, M68K_TIMING_OF(cpu) == M68K_TIMING_EXACT
                                        ? cpu->irq_event_at : cpu->cycles);
                taken = true;
            }
            continue;
        }
        /*
         * One more instruction runs before the new level is sampled. Its
         * cycles count after the acknowledge time, and it gets no refresh
         * check of its own.
         */
        uint64_t at = cpu->cycles;
        cpu->irq_in_delay = true;
        uint32_t cyc = cpu->stopped ? 0u : exec_one(cpu, false);
        cpu->irq_in_delay = false;
        cpu->irq_level = cpu->irq_delay_level;
        if (cpu->irq_event == IRQ_EVENT_CHECK) {
            cpu->irq_event = IRQ_EVENT_NONE;
        }
        if (m68k_irq_ready(cpu)) {
            (void)take_irq(cpu, at);
            taken = true;
        }
        (void)cyc;
    }
    if (would_take && !taken) {
        cpu->irq_deferred_lost_total++;
    }
}

uint32_t m68k_step(m68k_t *cpu) {
    if (cpu->faulted) {
        return 0u;
    }

    if (!cpu->irq_on_run_only && m68k_irq_ready(cpu) && !held_to_test_point(cpu)) {
        return take_irq(cpu, cpu->cycles);
    }

    if (cpu->stopped) {
        bulk_skip(cpu, 4u);
        cpu->cycles += 4u;
        return 4u;
    }

    uint32_t cyc = exec_one(cpu, true);
    if (cpu->irq_event != IRQ_EVENT_NONE && !held_to_test_point(cpu)) {
        /*
         * Relaxed modes settle, then serve: the acknowledge time is settled
         * time, as when translated code raised the request (EXP-0035).
         */
        if (M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT) (void)bulk_settle_now(cpu);
        m68k_service_irq_event(cpu);
    }
    return cyc;
}

/*
 * 68000 code run from a native routine until it returns to the sentinel in
 * the slot at ret_sp - 4 (m68k_call and m68k_resume in m68k.h).
 */
static uint32_t run_from_native(m68k_t *cpu, uint32_t pc, uint32_t ret_sp) {
    if (cpu->faulted) return 0u;
    const uint32_t resume_pc = cpu->pc;
    const bool long_move = cpu->io_long_move;
    const bool between = cpu->between_test_points;
    const bool relaxed = M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT;
    /* Nothing is handed back once 68000 code has run (nat_decline). */
    cpu->native_decline_pc = 0u;
    /*
     * Exact timing: the bus refresh as m68k_run charges it, at these
     * instructions' starts (EXP-0063). The native routine has charged the
     * refreshes due before (nat_spend) and goes on from refresh_at after.
     */
    write32(cpu, ret_sp - 4u, M68K_CALL_SENTINEL); /* the return address slot */
    /*
     * The present: bus time the native routine's own accesses added so far
     * (io_cycles: wait states, halts) goes into cycles, as the hook would
     * put it there, the part not spent halted counting as instruction time.
     * (nat_spend puts its time into cycles directly.)
     */
    const uint32_t halted0 = cpu->io_halt_cycles < cpu->io_cycles ? cpu->io_halt_cycles : cpu->io_cycles;
    cpu->insn_cycles_total += cpu->io_cycles - halted0;
    cpu->cycles += cpu->io_cycles;
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    const uint64_t from = cpu->cycles;
    const uint64_t insns0 = cpu->instructions;
    cpu->pc = pc;
    /*
     * Relaxed timing: the code's bus accesses see settled time, as under
     * m68k_run, where the interpreter settles between instructions and
     * translated code before each access (EXP-0049). So settle the native
     * routine's time so far here and each interpreted instruction below; a
     * translated run settles its own.
     */
    if (relaxed) (void)bulk_settle_now(cpu);
    while (!cpu->faulted) {
        if (cpu->pc == M68K_CALL_SENTINEL && cpu->a[7] == ret_sp) {
            break;
        }
        /*
         * Not returning: the sentinel reached with A7 elsewhere, the return
         * address dropped (A7 above its slot: the code unwinds the native
         * routine's frame), a STOP, or too many instructions. The native
         * routine cannot go on; the CPU faults here (m68k.h).
         */
        if (cpu->pc == M68K_CALL_SENTINEL || cpu->a[7] > ret_sp || cpu->stopped ||
            cpu->instructions - insns0 >= M68K_CALL_MAX_INSNS) {
            cpu->stopped = false;
            cpu->faulted = true;
            cpu->fault_pc = cpu->pc;
            cpu->fault_opcode = 0u;
            cpu->fault_native = cpu->native_active;
            break;
        }
        if (cpu->aot_run != NULL) {
            /*
             * Translated code where there is some, as m68k_run runs it (in a
             * relaxed mode, from settled time). It stops at the sentinel,
             * where no block starts, and at anything aot_io_break reports;
             * the interpreter then runs the next instruction.
             */
            if (relaxed) (void)bulk_settle_now(cpu);
            const uint64_t i0 = cpu->instructions;
            const uint64_t nested0 = cpu->call_interp_insns_total + cpu->call_aot_insns_total;
            const uint32_t ran = cpu->aot_run(cpu, UINT32_C(1) << 20);
            const uint64_t nested = cpu->call_interp_insns_total + cpu->call_aot_insns_total - nested0;
            cpu->call_aot_insns_total += cpu->instructions - i0 - nested;
            if (ran != 0u) {
                continue;
            }
            if (cpu->faulted || cpu->pc == M68K_CALL_SENTINEL) continue;
        }
        const uint64_t i0 = cpu->instructions;
        const uint64_t nested0 = cpu->call_interp_insns_total + cpu->call_aot_insns_total;
        STEP_HIST(2, cpu->pc);
        (void)exec_one(cpu, true);
        if (relaxed) (void)bulk_settle_now(cpu);
        const uint64_t nested = cpu->call_interp_insns_total + cpu->call_aot_insns_total - nested0;
        cpu->call_interp_insns_total += cpu->instructions - i0 - nested;
    }
    const uint32_t took = (uint32_t)(cpu->cycles - from);
    /* The 68000 code's halts are not the native routine's (m68k_native_refresh). */
    cpu->native_halts_seen = cpu->halts_total;
    cpu->io_long_move = long_move;
    cpu->between_test_points = between;
    if (!cpu->faulted) cpu->pc = resume_pc;
    return took;
}

/* A 68000 subroutine run from a native routine (see m68k.h). */
uint32_t m68k_call(m68k_t *cpu, uint32_t entry) {
    if (cpu->faulted) return 0u;
    const uint32_t sp = cpu->a[7];
    cpu->a[7] = sp - 4u;
    return run_from_native(cpu, entry, sp);
}

/* The rest of a native routine on the interpreter (see m68k.h). */
uint32_t m68k_resume(m68k_t *cpu, uint32_t pc, uint32_t ret_sp) {
    return run_from_native(cpu, pc, ret_sp);
}

/* Fetch and execute one instruction, adding its cycles to cpu->cycles. */
static uint32_t exec_one(m68k_t *cpu, bool refresh_check) {
#ifdef MDRT_TRACE_HOOK
    /* Debug builds only: report each instruction start (EXP-0019). */
    if (refresh_check) mdrt_trace_insn(cpu);
#endif
    if (cpu->io_cycles == 0u) {
        cpu->io_halt_cycles = 0u; /* a halt already folded into cycles */
    }
    uint32_t op_pc = cpu->pc;
    uint16_t op = fetch16(cpu);
    uint32_t cyc = 0u;
    uint32_t refresh = 0u;
    cpu->io_long_move = (op & 0xF000u) == 0x2000u;
    if (refresh_check && cpu->refresh_period != 0u && cpu->cycles >= cpu->refresh_at) {
        cpu->refresh_at = cpu->cycles + cpu->refresh_period;
        cpu->cycles += 2u;
        cpu->delay_cycles_total += 2u;
        refresh = 2u;
    }

    switch (op >> 12) {
    case 0x0: cyc = exec_group0(cpu, op, op_pc); break;
    case 0x1: cyc = exec_move(cpu, op, op_pc, SZ_B); break;
    case 0x2: cyc = exec_move(cpu, op, op_pc, SZ_L); break;
    case 0x3: cyc = exec_move(cpu, op, op_pc, SZ_W); break;
    case 0x4: cyc = exec_group4(cpu, op, op_pc); break;
    case 0x5: cyc = exec_group5(cpu, op, op_pc); break;
    case 0x6: cyc = exec_group6(cpu, op); break;
    case 0x7:
        if ((op & 0x0100u) != 0u) {
            cyc = fault_op(cpu, op, op_pc);
        } else {
            uint32_t v = (uint32_t)(int32_t)(int8_t)(op & 0xFFu);
            cpu->d[(op >> 9) & 7u] = v;
            set_nz_vc0(cpu, v, SZ_L);
            cyc = 4u;
        }
        break;
    case 0x8: cyc = exec_group8(cpu, op, op_pc); break;
    case 0x9: cyc = exec_add_sub(cpu, op, op_pc, false); break;
    case 0xB: cyc = exec_groupB(cpu, op, op_pc); break;
    case 0xC: cyc = exec_groupC(cpu, op, op_pc); break;
    case 0xD: cyc = exec_add_sub(cpu, op, op_pc, true); break;
    case 0xE: cyc = exec_groupE(cpu, op, op_pc); break;
    default:
        cyc = fault_op(cpu, op, op_pc);
        break;
    }

    cpu->io_long_move = false;
    if (M68K_TIMING_OF(cpu) == M68K_TIMING_TRANSFER) {
        cpu->between_test_points = !m68k_is_test_point(op);
    }
    if (!cpu->faulted) {
        cpu->instructions++;
        cpu->cycles += cpu->io_cycles + cyc;
        uint32_t halted = cpu->io_halt_cycles < cpu->io_cycles
            ? cpu->io_halt_cycles : cpu->io_cycles;
        cpu->insn_cycles_total += cpu->io_cycles - halted + cyc;
    }
    uint32_t io = cpu->io_cycles;
    cpu->io_cycles = 0u;
    cpu->io_halt_cycles = 0u;
    return cyc + refresh + io;
}

void m68k_refresh_shift(m68k_t *cpu, uint64_t *deadline, uint32_t shift) {
    if (cpu->refresh_period == 0u || shift == 0u || cpu->subcycle_units == 0u) {
        return;
    }
    int64_t u = (int64_t)cpu->subcycle_units;
    uint32_t slack = (*deadline == cpu->refresh_adjusted_at) ? cpu->refresh_slack : 0u;
    int64_t need = (int64_t)*deadline * u - (int64_t)slack + (int64_t)shift;
    uint64_t at = (uint64_t)((need + u - 1) / u);
    cpu->refresh_slack = (uint32_t)((int64_t)at * u - need);
    cpu->refresh_adjusted_at = at;
    *deadline = at;
}

void m68k_halt_until(m68k_t *cpu, uint64_t new_now, uint32_t shift) {
    if (new_now <= m68k_now(cpu)) {
        return;
    }
    bulk_skip(cpu, new_now - m68k_now(cpu));
    cpu->halts_total++;
    if (!cpu->io_in_block) {
        cpu->io_halt_cycles += (uint32_t)(new_now - m68k_now(cpu));
    }
    cpu->io_cycles = (uint32_t)(new_now - cpu->cycles);
    if (cpu->io_in_block) {
        cpu->io_refresh_shift = shift;
    } else {
        m68k_refresh_shift(cpu, &cpu->refresh_at, shift);
    }
}

/*
 * Run until cpu->cycles reaches its starting value plus target_cycles. Bus
 * stalls charged directly to cpu->cycles (VDP DMA) count toward the target.
 */
static uint32_t m68k_run_inner(m68k_t *cpu, uint32_t target_cycles);

uint32_t m68k_run(m68k_t *cpu, uint32_t target_cycles) {
    MDRT_PROF_BEGIN(prof_run);
    uint32_t ran = m68k_run_inner(cpu, target_cycles);
    if (M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT) {
        ran += bulk_settle_now(cpu);
    }
    MDRT_PROF_END(prof_run, MDRT_PROF_RUN);
    return ran;
}

static uint32_t m68k_run_inner(m68k_t *cpu, uint32_t target_cycles) {
    const uint64_t start = cpu->cycles;
    const uint64_t end = start + target_cycles;
    cpu->run_end = end; /* EXP-0100: nat_body_budget */
    /*
     * In a relaxed mode cpu->cycles is settled time before every budget:
     * settle time added since the last settle (outside m68k_run, or by an
     * interrupt taken on entry) before the first one.
     */
    const bool bulk = M68K_TIMING_OF(cpu) != M68K_TIMING_EXACT;
    const bool transfer = M68K_TIMING_OF(cpu) == M68K_TIMING_TRANSFER;
    /*
     * Transfer mode: the running time (instruction and settled delay cycles,
     * not halted or stopped time) at the first boundary at or after the
     * target, once seen.
     */
    uint64_t target_at = UINT64_MAX;
    /* True once translated code has run instructions in this call. */
    bool aot_ran = false;
    if (bulk) (void)bulk_settle_now(cpu);
    if (cpu->irq_on_run_only) {
        /* Interrupts are sampled when a run starts (see irq_on_run_only). */
        if (target_cycles == 0u || cpu->faulted) {
            return (uint32_t)(cpu->cycles - start);
        }
        if (!cpu->skip_entry_sample && m68k_irq_ready(cpu)) {
            MDRT_PROF_BEGIN(prof_irq);
            (void)take_irq(cpu, cpu->cycles);
            MDRT_PROF_END(prof_irq, MDRT_PROF_IRQ);
            if (bulk) (void)bulk_settle_now(cpu);
        }
        cpu->skip_entry_sample = false;
        if (cpu->stopped) {
            if (cpu->cycles < end) {
                bulk_skip(cpu, end - cpu->cycles);
                cpu->cycles = end;
            }
            return (uint32_t)(cpu->cycles - start);
        }
    }
    /*
     * Multi-instruction steps get the instruction-cycle budget that reaches
     * the target once settled, computed only where a step uses it, and
     * every step is settled before the loop tests the target.
     */
    while (!cpu->faulted) {
        if (!transfer) {
            if (cpu->cycles >= end || cpu->run_break) break;
        } else {
            if (cpu->cycles >= end && target_at == UINT64_MAX) {
                target_at = cpu->insn_cycles_total + cpu->delay_cycles_total;
            }
            if (!cpu->between_test_points) {
                if (cpu->cycles >= end || cpu->run_break) break;
            } else if (cpu->cycles >= end || cpu->run_break || cpu->irq_event != 0u ||
                       (!cpu->irq_on_run_only && m68k_irq_ready(cpu))) {
                if (at_static_test_point(cpu)) {
                    /*
                     * A listed boundary is a test point: serve a waiting
                     * request as after a test point instruction (settle,
                     * then serve), then end the run or go on.
                     */
                    cpu->between_test_points = false;
                    if (cpu->irq_event != 0u) {
                        (void)bulk_settle_now(cpu);
                        m68k_service_irq_event(cpu);
                        (void)bulk_settle_now(cpu);
                    }
                    continue;
                }
                /*
                 * Something waits for the next test point: go on to it one
                 * instruction at a time, so translated code and the idle
                 * skip cannot pass it.
                 */
                MDRT_PROF_BEGIN(prof_hold);
#ifdef MDRT_PROFILE
                const uint64_t prof_hold_insns = cpu->instructions;
#endif
                const uint64_t held_insns0 = cpu->instructions;
                STEP_HIST(1, cpu->pc);
                const uint32_t held = m68k_step(cpu);
                if (aot_ran) cpu->held_insns_total += cpu->instructions - held_insns0;
                MDRT_PROF_END(prof_hold, MDRT_PROF_STEP);
                MDRT_PROF_EVENT(MDRT_EV_STEP_INSNS, cpu->instructions - prof_hold_insns);
                if (held == 0u) break;
                (void)bulk_settle_now(cpu);
                continue;
            }
        }
        const uint32_t rem = (uint32_t)(end - cpu->cycles);
        uint32_t step = 0u;
        bool irq_now = !cpu->irq_on_run_only && m68k_irq_ready(cpu);
        if (!cpu->stopped && !irq_now) {
            const uint32_t miss_key = cpu->pc | 1u;
            if (cpu->aot_run != NULL &&
                !(cpu->aot_run == cpu->aot_miss_fn &&
                  (miss_key == cpu->aot_miss_pc[0] || miss_key == cpu->aot_miss_pc[1]))) {
                MDRT_PROF_BEGIN(prof_aot);
#ifdef MDRT_PROFILE
                const uint64_t prof_aot_insns = cpu->instructions;
#endif
                const uint64_t aot_insns0 = cpu->instructions;
                cpu->aot_missed = false;
                step = cpu->aot_run(cpu, bulk ? m68k_bulk_budget(cpu, rem) : rem);
                if (cpu->instructions != aot_insns0) aot_ran = true;
                if (step == 0u && cpu->aot_missed) {
                    /* No block here, ever: skip the call at this PC from now on. */
                    if (cpu->aot_miss_fn != cpu->aot_run) {
                        cpu->aot_miss_fn = cpu->aot_run;
                        cpu->aot_miss_pc[0] = 0u;
                        cpu->aot_miss_pc[1] = 0u;
                    }
                    cpu->aot_miss_pc[cpu->aot_miss_next] = miss_key;
                    cpu->aot_miss_next ^= 1u;
                }
                MDRT_PROF_END(prof_aot, MDRT_PROF_AOT);
                MDRT_PROF_EVENT(MDRT_EV_AOT_INSNS, cpu->instructions - prof_aot_insns);
                if (cpu->irq_event != 0u && !held_to_test_point(cpu)) {
                    /* Settle, then serve (aot_finish has settled already). */
                    if (bulk) (void)bulk_settle_now(cpu);
                    m68k_service_irq_event(cpu);
                    if (bulk) (void)bulk_settle_now(cpu);
                    continue;
                }
            }
            if (step == 0u && cpu->cycles < end && !cpu->faulted && !cpu->stopped &&
                !(!cpu->irq_on_run_only && m68k_irq_ready(cpu))) {
                MDRT_PROF_BEGIN(prof_idle);
#ifdef MDRT_PROFILE
                const uint64_t prof_idle_insns = cpu->instructions;
#endif
                step = try_idle_spin_skip(cpu, (uint32_t)(end - cpu->cycles));
                MDRT_PROF_END(prof_idle, MDRT_PROF_IDLE);
                MDRT_PROF_EVENT(MDRT_EV_IDLE_INSNS, cpu->instructions - prof_idle_insns);
            }
        }
        if (step == 0u && cpu->stopped && !irq_now) {
            /* A stopped CPU idles until the end of the budget. */
            bulk_skip(cpu, end - cpu->cycles);
            cpu->cycles = end;
            break;
        }
        if (step == 0u) {
            MDRT_PROF_BEGIN(prof_step);
#ifdef MDRT_PROFILE
            const uint64_t prof_step_insns = cpu->instructions;
#endif
            STEP_HIST(0, cpu->pc);
            step = m68k_step(cpu);
            MDRT_PROF_END(prof_step, MDRT_PROF_STEP);
            MDRT_PROF_EVENT(MDRT_EV_STEP_INSNS, cpu->instructions - prof_step_insns);
            if (step == 0u) break;
        }
        if (bulk) (void)bulk_settle_now(cpu);
    }
    if (target_at != UINT64_MAX) {
        const uint64_t late = cpu->insn_cycles_total + cpu->delay_cycles_total - target_at;
        if (late > cpu->lateness_max) cpu->lateness_max = (uint32_t)late;
    }
    return (uint32_t)(cpu->cycles - start);
}
