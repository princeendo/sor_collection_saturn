/*
 * Memory access for native routines (EXP-0043, the native rewrite).
 *
 * A native routine works on the game's own memory through 68000 addresses:
 * work RAM ($E00000-$FFFFFF, 64 KiB mirrored) in bus order and the
 * cartridge image from address 0. On a big-endian target (the SH-2) a
 * read or write is one load or store; on the host it assembles bytes. Any
 * other address goes through the CPU's bus callbacks, so device access
 * keeps working and wait states are charged as usual.
 *
 * As on the 68000, addresses are 24 bits. Word and long accesses at odd
 * addresses are the caller's business: the original code never makes them
 * (they would be address errors), and on the host they are well defined.
 * A word or long access that runs off the end of work RAM wraps within it,
 * as in the interpreter.
 */
#ifndef NATIVE_NATIVE_H
#define NATIVE_NATIVE_H

#include <stdint.h>

#include "m68k.h"

#define NAT_ADDR_MASK 0x00FFFFFFu
#define NAT_WRAM_BASE 0x00E00000u
#define NAT_WRAM_MASK 0x0000FFFFu

#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__ && \
    (defined(__GNUC__) || defined(__clang__))
#define NAT_BIG_ENDIAN 1
typedef uint16_t nat_u16_alias __attribute__((may_alias));
typedef uint32_t nat_u32_alias __attribute__((may_alias));
#else
#define NAT_BIG_ENDIAN 0
#endif

static inline uint16_t nat_be16(const uint8_t *p) {
#if NAT_BIG_ENDIAN
    return *(const nat_u16_alias *)(const void *)p;
#else
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
#endif
}

static inline uint32_t nat_be32(const uint8_t *p) {
#if NAT_BIG_ENDIAN
    return *(const nat_u32_alias *)(const void *)p;
#else
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
#endif
}

static inline void nat_put16(uint8_t *p, uint16_t v) {
#if NAT_BIG_ENDIAN
    *(nat_u16_alias *)(void *)p = v;
#else
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
#endif
}

static inline void nat_put32(uint8_t *p, uint32_t v) {
#if NAT_BIG_ENDIAN
    *(nat_u32_alias *)(void *)p = v;
#else
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
#endif
}

static inline uint8_t nat_r8(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) return cpu->bus.fast_wram[a & NAT_WRAM_MASK];
    if (a < cpu->bus.fast_rom_size && cpu->bus.fast_rom != 0) return cpu->bus.fast_rom[a];
    return cpu->bus.read8(cpu->bus.bus_ctx, a);
}

static inline uint16_t nat_r16(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 1u) return nat_be16(cpu->bus.fast_wram + off);
        return (uint16_t)(((uint16_t)cpu->bus.fast_wram[off] << 8) | cpu->bus.fast_wram[0]);
    }
    if (a + 1u < cpu->bus.fast_rom_size && cpu->bus.fast_rom != 0) return nat_be16(cpu->bus.fast_rom + a);
    return cpu->bus.read16(cpu->bus.bus_ctx, a);
}

static inline uint32_t nat_r32(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 3u) return nat_be32(cpu->bus.fast_wram + off);
        return ((uint32_t)nat_r16(cpu, a) << 16) | nat_r16(cpu, (a & ~NAT_WRAM_MASK) | ((off + 2u) & NAT_WRAM_MASK));
    }
    if (a + 3u < cpu->bus.fast_rom_size && cpu->bus.fast_rom != 0) return nat_be32(cpu->bus.fast_rom + a);
    return cpu->bus.read32(cpu->bus.bus_ctx, a);
}

static inline void nat_w8(m68k_t *cpu, uint32_t addr, uint8_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) {
        cpu->bus.fast_wram[a & NAT_WRAM_MASK] = v;
        return;
    }
    cpu->bus.write8(cpu->bus.bus_ctx, a, v);
}

static inline void nat_w16(m68k_t *cpu, uint32_t addr, uint16_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 1u) {
            nat_put16(cpu->bus.fast_wram + off, v);
        } else {
            cpu->bus.fast_wram[off] = (uint8_t)(v >> 8);
            cpu->bus.fast_wram[0] = (uint8_t)v;
        }
        return;
    }
    cpu->bus.write16(cpu->bus.bus_ctx, a, v);
}

static inline void nat_w32(m68k_t *cpu, uint32_t addr, uint32_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && cpu->bus.fast_wram != 0) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 3u) {
            nat_put32(cpu->bus.fast_wram + off, v);
        } else {
            nat_w16(cpu, a, (uint16_t)(v >> 16));
            nat_w16(cpu, (a & ~NAT_WRAM_MASK) | ((off + 2u) & NAT_WRAM_MASK), (uint16_t)v);
        }
        return;
    }
    cpu->bus.write32(cpu->bus.bus_ctx, a, v);
}

/*
 * Direct access for the hot paths. The runtime gives native routines the
 * CPU's fast work RAM and cartridge pointers (bus.fast_wram, bus.fast_rom);
 * a routine that needs them and finds them missing faults (nat_fault).
 *
 * nat_ram_*: `ram` is nat_wram(cpu); the address is a 68000 address in work
 * RAM, of which only the low 16 bits count (the 64 KiB mirror). Words and
 * longs must not straddle the end of work RAM (the original's never do:
 * they would be odd).
 */
static inline uint8_t *nat_wram(m68k_t *cpu) {
    return cpu->bus.fast_wram;
}
static inline uint8_t nat_ram_r8(const uint8_t *ram, uint32_t addr) {
    return ram[addr & NAT_WRAM_MASK];
}
static inline uint16_t nat_ram_r16(const uint8_t *ram, uint32_t addr) {
    return nat_be16(ram + (addr & NAT_WRAM_MASK));
}
static inline uint32_t nat_ram_r32(const uint8_t *ram, uint32_t addr) {
    return nat_be32(ram + (addr & NAT_WRAM_MASK));
}
static inline void nat_ram_w8(uint8_t *ram, uint32_t addr, uint8_t v) {
    ram[addr & NAT_WRAM_MASK] = v;
}
static inline void nat_ram_w16(uint8_t *ram, uint32_t addr, uint16_t v) {
    nat_put16(ram + (addr & NAT_WRAM_MASK), v);
}
static inline void nat_ram_w32(uint8_t *ram, uint32_t addr, uint32_t v) {
    nat_put32(ram + (addr & NAT_WRAM_MASK), v);
}

static inline bool nat_in_wram(uint32_t addr) {
    return (addr & NAT_ADDR_MASK) >= NAT_WRAM_BASE;
}

/*
 * A host pointer to the `len` bytes at a 68000 address when all of them are
 * in the cartridge image or in work RAM (without wrapping), else NULL.
 */
static inline const uint8_t *nat_host(m68k_t *cpu, uint32_t addr, uint32_t len) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (cpu->bus.fast_rom != 0 && a < cpu->bus.fast_rom_size && len <= cpu->bus.fast_rom_size - a) {
        return cpu->bus.fast_rom + a;
    }
    if (cpu->bus.fast_wram != 0 && a >= NAT_WRAM_BASE && len <= NAT_WRAM_MASK + 1u - (a & NAT_WRAM_MASK)) {
        return cpu->bus.fast_wram + (a & NAT_WRAM_MASK);
    }
    return 0;
}

/*
 * A native routine met a case it does not handle (its input outside the
 * memory it was written for): stop the CPU as an illegal instruction at the
 * call's return address would, so the run ends visibly. Returns 0 cycles.
 */
static inline uint32_t nat_fault(m68k_t *cpu) {
    cpu->faulted = true;
    cpu->fault_pc = cpu->pc;
    cpu->fault_opcode = 0u;
    return 0u;
}

/* The low word of a data register, and a write of only the low word. */
static inline uint16_t nat_dw(const m68k_t *cpu, unsigned n) {
    return (uint16_t)cpu->d[n];
}
static inline void nat_set_dw(m68k_t *cpu, unsigned n, uint16_t v) {
    cpu->d[n] = (cpu->d[n] & 0xFFFF0000u) | v;
}

/* A 16-bit index register value as the 68000 adds it: sign-extended. */
static inline uint32_t nat_sx16(uint16_t v) {
    return (uint32_t)(int32_t)(int16_t)v;
}

#endif
