/*
 * Memory access for native routines (EXP-0043, the native rewrite).
 *
 * A native routine works on the game's own memory through 68000 addresses:
 * work RAM ($E00000-$FFFFFF, 64 KiB mirrored) in bus order and the
 * cartridge image from address 0. On a big-endian target (the SH-2) a word
 * read or write is one 16-bit load or store; on the host it assembles
 * bytes. Any other address goes through the CPU's bus callbacks, so device
 * access keeps working and wait states are charged as usual.
 *
 * Alignment. The 68000 needs words and longs at even addresses only, and
 * faults (address error) on odd ones; the SH-2 needs a 32-bit access at a
 * multiple of 4. So every long here is two 16-bit accesses, and the only
 * memory primitives are nat_be16 and nat_put16, which assume an even
 * address: callers use them only where the original 68000 code makes a
 * word or long access at that address (it would have faulted on an odd
 * one). The work RAM and cartridge buffers must be at least 2-byte aligned
 * on the host and 4-byte aligned on the Saturn.
 *
 * With NAT_CHECK_ALIGN defined (host check builds: the replay harness and
 * native_parity.sh), each primitive checks its host pointer against the
 * strictest rule of a target that has its access width (2 bytes) and
 * calls nat_align_fail on a miss: a trap, or the test's own function when
 * NAT_ALIGN_FAIL_HOOK is defined.
 *
 * As on the 68000, addresses are 24 bits. A word or long access that runs
 * off the end of work RAM wraps within it, as in the interpreter.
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
#else
#define NAT_BIG_ENDIAN 0
#endif

#ifdef NAT_CHECK_ALIGN
#ifdef NAT_ALIGN_FAIL_HOOK
void nat_align_fail(const void *p, unsigned width);
#else
static inline void nat_align_fail(const void *p, unsigned width) {
    (void)p;
    (void)width;
    __builtin_trap();
}
#endif
/* An access of `width` bytes at host pointer p must be `width`-aligned. */
#define NAT_ALIGN_CHECK(p, width)                                              \
    do {                                                                       \
        if (((uintptr_t)(const void *)(p) & ((width) - 1u)) != 0u) {         \
            nat_align_fail((const void *)(p), (width));                        \
        }                                                                      \
    } while (0)
#else
#define NAT_ALIGN_CHECK(p, width) ((void)0)
#endif

/*
 * NAT_FIXED_WRAM (Saturn port with natives, EXP-0094): the name of the one
 * work RAM buffer the runtime ever gets (bus.fast_wram). Its address is a
 * link-time constant, so an access needs neither a load of the pointer
 * (which every store through a byte pointer forces again) nor its null
 * test. A word access at an even address never straddles the end of work
 * RAM, so word reads and writes skip that test too; a long at $FFFE still
 * wraps. Host builds leave it undefined: the replay harness and the access
 * log give the CPU other buffers or none.
 */
#ifdef NAT_FIXED_WRAM
extern uint8_t NAT_FIXED_WRAM[];
#define NAT_FAST_WRAM(cpu) ((void)(cpu), (uint8_t *)NAT_FIXED_WRAM)
#define NAT_HAS_WRAM(cpu) ((void)(cpu), 1)
#define NAT_WORD_IN_WRAM(off) ((void)(off), 1)
#else
#define NAT_FAST_WRAM(cpu) ((cpu)->bus.fast_wram)
#define NAT_HAS_WRAM(cpu) ((cpu)->bus.fast_wram != 0)
#define NAT_WORD_IN_WRAM(off) ((off) <= NAT_WRAM_MASK - 1u)
#endif

/*
 * NAT_FIXED_ROM, NAT_FIXED_ROM_SIZE (Saturn port with natives, EXP-0094):
 * the cartridge image's fixed address and size (bus.fast_rom,
 * fast_rom_size; the port halts at boot if the loaded image's size
 * differs), so ROM reads need no loads through the CPU either.
 */
#ifdef NAT_FIXED_ROM
#define NAT_FAST_ROM(cpu) ((void)(cpu), (const uint8_t *)(uintptr_t)(NAT_FIXED_ROM))
#define NAT_ROM_SIZE(cpu) ((void)(cpu), (uint32_t)(NAT_FIXED_ROM_SIZE))
#define NAT_HAS_ROM(cpu) ((void)(cpu), 1)
#else
#define NAT_FAST_ROM(cpu) ((cpu)->bus.fast_rom)
#define NAT_ROM_SIZE(cpu) ((cpu)->bus.fast_rom_size)
#define NAT_HAS_ROM(cpu) ((cpu)->bus.fast_rom != 0)
#endif

/* The two memory primitives: a big-endian word at an even address. */
static inline uint16_t nat_be16(const uint8_t *p) {
    NAT_ALIGN_CHECK(p, 2u);
#if NAT_BIG_ENDIAN
    return *(const nat_u16_alias *)(const void *)p;
#else
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
#endif
}

static inline void nat_put16(uint8_t *p, uint16_t v) {
    NAT_ALIGN_CHECK(p, 2u);
#if NAT_BIG_ENDIAN
    *(nat_u16_alias *)(void *)p = v;
#else
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
#endif
}

/* A long is two words: a 68000 long is only word-aligned. */
static inline uint32_t nat_be32(const uint8_t *p) {
    return ((uint32_t)nat_be16(p) << 16) | nat_be16(p + 2);
}

static inline void nat_put32(uint8_t *p, uint32_t v) {
    nat_put16(p, (uint16_t)(v >> 16));
    nat_put16(p + 2, (uint16_t)v);
}

/* The cartridge census hook (M2.1a, m68k.h) sees native reads too. */
#ifdef MDRT_TRACE_HOOK
#define NAT_ROM_HOOK(cpu, a, n)                                                    \
    do {                                                                           \
        if (mdrt_trace_rom_read != 0) mdrt_trace_rom_read((cpu), (a), (n));        \
    } while (0)
#else
#define NAT_ROM_HOOK(cpu, a, n) ((void)0)
#endif

static inline uint8_t nat_r8(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) return NAT_FAST_WRAM(cpu)[a & NAT_WRAM_MASK];
    if (a < NAT_ROM_SIZE(cpu) && NAT_HAS_ROM(cpu)) {
        NAT_ROM_HOOK(cpu, a, 1u);
        return NAT_FAST_ROM(cpu)[a];
    }
    return cpu->bus.read8(cpu->bus.bus_ctx, a);
}

static inline uint16_t nat_r16(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (NAT_WORD_IN_WRAM(off)) return nat_be16(NAT_FAST_WRAM(cpu) + off);
        return (uint16_t)(((uint16_t)NAT_FAST_WRAM(cpu)[off] << 8) | NAT_FAST_WRAM(cpu)[0]);
    }
    if (a + 1u < NAT_ROM_SIZE(cpu) && NAT_HAS_ROM(cpu)) {
        NAT_ROM_HOOK(cpu, a, 2u);
        return nat_be16(NAT_FAST_ROM(cpu) + a);
    }
    return cpu->bus.read16(cpu->bus.bus_ctx, a);
}

static inline uint32_t nat_r32(m68k_t *cpu, uint32_t addr) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 3u) return nat_be32(NAT_FAST_WRAM(cpu) + off);
        return ((uint32_t)nat_r16(cpu, a) << 16) | nat_r16(cpu, (a & ~NAT_WRAM_MASK) | ((off + 2u) & NAT_WRAM_MASK));
    }
    if (a + 3u < NAT_ROM_SIZE(cpu) && NAT_HAS_ROM(cpu)) {
        NAT_ROM_HOOK(cpu, a, 4u);
        return nat_be32(NAT_FAST_ROM(cpu) + a);
    }
    return cpu->bus.read32(cpu->bus.bus_ctx, a);
}

static inline void nat_w8(m68k_t *cpu, uint32_t addr, uint8_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) {
        NAT_FAST_WRAM(cpu)[a & NAT_WRAM_MASK] = v;
        return;
    }
    cpu->bus.write8(cpu->bus.bus_ctx, a, v);
}

static inline void nat_w16(m68k_t *cpu, uint32_t addr, uint16_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (NAT_WORD_IN_WRAM(off)) {
            nat_put16(NAT_FAST_WRAM(cpu) + off, v);
        } else {
            NAT_FAST_WRAM(cpu)[off] = (uint8_t)(v >> 8);
            NAT_FAST_WRAM(cpu)[0] = (uint8_t)v;
        }
        return;
    }
    if (cpu->bus.quick_write16 != 0 &&
        cpu->bus.quick_write16(cpu->bus.bus_ctx, a, v, (uint32_t)cpu->cycles)) {
        return;
    }
    cpu->bus.write16(cpu->bus.bus_ctx, a, v);
}

static inline void nat_w32(m68k_t *cpu, uint32_t addr, uint32_t v) {
    const uint32_t a = addr & NAT_ADDR_MASK;
    if (a >= NAT_WRAM_BASE && NAT_HAS_WRAM(cpu)) {
        const uint32_t off = a & NAT_WRAM_MASK;
        if (off <= NAT_WRAM_MASK - 3u) {
            nat_put32(NAT_FAST_WRAM(cpu) + off, v);
        } else {
            nat_w16(cpu, a, (uint16_t)(v >> 16));
            nat_w16(cpu, (a & ~NAT_WRAM_MASK) | ((off + 2u) & NAT_WRAM_MASK), (uint16_t)v);
        }
        return;
    }
    if (cpu->bus.quick_write16 != 0 &&
        cpu->bus.quick_write16(cpu->bus.bus_ctx, a, (uint16_t)(v >> 16), (uint32_t)cpu->cycles)) {
        const bool prev_lm = cpu->io_long_move;
        cpu->io_long_move = true;
        nat_w16(cpu, a + 2u, (uint16_t)v);
        cpu->io_long_move = prev_lm;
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
 * RAM, of which only the low 16 bits count (the 64 KiB mirror). A word
 * must not straddle the end of work RAM (it would be odd). A long at
 * $FFFE is even and legal: its low word wraps to the start, as on the bus.
 */
static inline uint8_t *nat_wram(m68k_t *cpu) {
    return NAT_FAST_WRAM(cpu);
}
static inline uint8_t nat_ram_r8(const uint8_t *ram, uint32_t addr) {
    return ram[addr & NAT_WRAM_MASK];
}
static inline uint16_t nat_ram_r16(const uint8_t *ram, uint32_t addr) {
    return nat_be16(ram + (addr & NAT_WRAM_MASK));
}
static inline uint32_t nat_ram_r32(const uint8_t *ram, uint32_t addr) {
    return ((uint32_t)nat_ram_r16(ram, addr) << 16) | nat_ram_r16(ram, addr + 2u);
}
static inline void nat_ram_w8(uint8_t *ram, uint32_t addr, uint8_t v) {
    ram[addr & NAT_WRAM_MASK] = v;
}
static inline void nat_ram_w16(uint8_t *ram, uint32_t addr, uint16_t v) {
    nat_put16(ram + (addr & NAT_WRAM_MASK), v);
}
static inline void nat_ram_w32(uint8_t *ram, uint32_t addr, uint32_t v) {
    nat_ram_w16(ram, addr, (uint16_t)(v >> 16));
    nat_ram_w16(ram, addr + 2u, (uint16_t)v);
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
    if (NAT_HAS_ROM(cpu) && a < NAT_ROM_SIZE(cpu) && len <= NAT_ROM_SIZE(cpu) - a) {
        NAT_ROM_HOOK(cpu, a, len);
        return NAT_FAST_ROM(cpu) + a;
    }
    if (NAT_HAS_WRAM(cpu) && a >= NAT_WRAM_BASE && len <= NAT_WRAM_MASK + 1u - (a & NAT_WRAM_MASK)) {
        return NAT_FAST_WRAM(cpu) + (a & NAT_WRAM_MASK);
    }
    return 0;
}

/*
 * A native routine met a case it does not handle (its input outside the
 * memory it was written for): stop the CPU as an illegal instruction at the
 * call's return address would, so the run ends visibly. Returns 0 cycles.
 * (Where the original would go on, with open bus reads or wrapping, a
 * routine hands itself back instead: nat_decline below.)
 */
static inline uint32_t nat_fault(m68k_t *cpu) {
    cpu->fault_native = cpu->native_active;
    cpu->faulted = true;
    cpu->fault_pc = cpu->pc;
    cpu->fault_opcode = 0u;
    return 0u;
}

/*
 * Time inside a native routine stands still for the bus unless the routine
 * moves it: before a device access (the VDP), a routine passes the
 * instruction time the original has spent since the last such call, so
 * the device sees the time the original's access would have (FIFO and DMA
 * waits depend on it). The routine then returns its cycles less the time
 * it moved this way (EXP-0045). The time goes straight into cycles, as
 * instruction time (task 7): the interpreter's hook and translated code's
 * direct call both keep it from there (translated code does not fold
 * io_cycles after a native call, so time left there was lost and stayed
 * behind for the next settle). In exact timing the bus refreshes due up to
 * the access are charged first (EXP-0063, m68k_native_refresh), so the
 * device sees them as it does the original's: YM2612 busy polls, VDP FIFO
 * waits and the Z80's $1FF6 timeline depend on that time.
 */
static inline void nat_spend(m68k_t *cpu, uint32_t cycles) {
#if !defined(MDRT_TIMING) || MDRT_TIMING == 0
    m68k_native_refresh(cpu, cycles, false);
#endif
    cpu->cycles += cycles;
    cpu->insn_cycles_total += cycles;
}

/*
 * Running 68000 code from a native routine (m68k_call and m68k_resume in
 * m68k.h; task 7). `*cycles` is the native routine's own time not yet
 * passed to the bus (what it would return so far): it is passed first, so
 * the 68000 code starts when the original's would, and *cycles is then 0.
 * The 68000 code's time stays in the present (it moves forward), so the
 * native routine counts nothing for it: it goes on adding its own
 * instruction times to *cycles and returns that. Afterwards the registers,
 * SR and memory are as the 68000 code left them; on cpu->faulted the
 * native routine returns at once.
 *
 * nat_call: a JSR or BSR to the subroutine at `entry` (its RTS included).
 */
static inline void nat_call(m68k_t *cpu, uint32_t entry, uint32_t *cycles) {
    nat_spend(cpu, *cycles);
    *cycles = 0u;
    (void)m68k_call(cpu, entry);
}

/*
 * The routine's own RTS ran as 68000 code: the hook (or a native caller)
 * adds 16 for it again, so the routine returns 16 less, modulo 2^32 (all
 * routine cycle counts are uint32_t sums, so the two cancel).
 */
#define NAT_RTS_RAN (0u - 16u)

/*
 * The routine itself from `pc` (its entry, or a point of its own code)
 * where the stack holds nothing of it (A7 at the routine's entry value, the
 * return address slot below it): the 68000 code returns through the
 * routine's own RTS. The native routine then returns *cycles (NAT_RTS_RAN).
 */
static inline void nat_tail(m68k_t *cpu, uint32_t pc, uint32_t *cycles) {
    nat_spend(cpu, *cycles);
    *cycles = NAT_RTS_RAN;
    const uint32_t sp = cpu->a[7];
    cpu->a[7] = sp - 4u;
    (void)m68k_resume(cpu, pc, sp);
}

/*
 * The rest of the routine from `pc` with its own data on the stack:
 * `entry_sp` is A7 at the native routine's entry, and A7 and the stack
 * below entry_sp - 4 must be as the original has them at `pc` (its return
 * address slot gets the sentinel). As nat_tail otherwise.
 */
static inline void nat_resume(m68k_t *cpu, uint32_t pc, uint32_t entry_sp, uint32_t *cycles) {
    nat_spend(cpu, *cycles);
    *cycles = NAT_RTS_RAN;
    (void)m68k_resume(cpu, pc, entry_sp);
}

/*
 * A JSR to `entry` (an address from a table or register): the native
 * routine there called as C when there is one (*cycles then gets its body
 * and RTS, not yet passed to the bus), else the 68000 code (nat_call).
 */
static inline void nat_jsr(m68k_t *cpu, uint32_t entry, uint32_t *cycles) {
    const m68k_native_fn fn = m68k_native_at(cpu, entry);
    nat_spend(cpu, *cycles);
    *cycles = 0u;
    if (fn != 0) {
        cpu->native_calls_total++;
        cpu->native_decline_pc = 0u; /* only the hook's own call may hand back */
        const uint32_t outer = cpu->native_active;
        cpu->native_active = entry & NAT_ADDR_MASK;
        *cycles = fn(cpu) + 16u;
        cpu->native_active = outer;
        return;
    }
    (void)m68k_call(cpu, entry);
}

/*
 * Hand the whole routine at `entry` back to the 68000 code, before the
 * native routine has changed anything (registers, memory, time): for a
 * case it leaves to the original (task 7). When the interpreter's hook or
 * translated code's direct call is calling it, the caller then makes the
 * call as the 68000 does (EXP-0050), so the original runs with a real
 * return address and interrupts, and returns through its own RTS or drops
 * its return address. Called any other way (nat_jsr, from another native
 * routine's C), the routine runs from its entry inside the call
 * (nat_tail), where it must return. The native routine returns what this
 * returns.
 */
static inline uint32_t nat_decline(m68k_t *cpu, uint32_t entry) {
    if (cpu->native_decline_pc == (entry & NAT_ADDR_MASK)) {
        cpu->native_declined = true;
        return 0u;
    }
    uint32_t cycles = 0u;
    nat_tail(cpu, entry, &cycles);
    return cycles;
}

/*
 * Called at a routine's entry (before any 68000 code runs inside it): is
 * the interpreter's hook or translated code's direct call calling it, so
 * that it may hand the rest of itself off part way (nat_rest)? False when
 * another native routine calls it from C (nat_jsr, a direct call).
 */
static inline bool nat_top_level(const m68k_t *cpu, uint32_t entry) {
    return cpu->native_decline_pc == (entry & NAT_ADDR_MASK);
}

/*
 * The rest of the routine from `pc` as 68000 code (EXP-0060), with A7, the
 * stack below entry_sp - 4, the registers and SR as the original has them
 * at `pc`; `cycles` is the routine's own time so far, not yet passed to the
 * bus. Top-level (nat_top_level at entry), it is handed off: the caller
 * writes the return address into the slot and goes on at `pc` as ordinary
 * code, which can take interrupts and wait for a frame (a hit-stop, a
 * section's script). Otherwise it runs inside the call (nat_resume), where
 * such a wait stops the CPU. The routine returns what this returns.
 */
static inline uint32_t nat_rest(m68k_t *cpu, bool top, uint32_t pc, uint32_t entry_sp, uint32_t cycles) {
    if (top) {
        cpu->native_handoff_pc = pc & NAT_ADDR_MASK;
        return cycles;
    }
    nat_resume(cpu, pc, entry_sp, &cycles);
    return cycles;
}

/*
 * EXP-0100: the instruction cycles a routine body may run before the
 * current m68k_run's end (cpu->run_end), where the caller raises its next
 * interrupt or event. A long routine that stops within it and hands the
 * rest to the 68000 code (nat_rest) leaves the interrupt to be taken where
 * the original takes it. Kept short of the end by the bus refreshes and
 * settle delays the body's time may carry (2 cycles in 128, rounded up,
 * plus 4), so the 68000 code, not the routine, reaches the end. 0 when the
 * run's end has passed, or a routine is not called from inside a run.
 */
static inline uint32_t nat_body_budget(const m68k_t *cpu) {
    const uint64_t now = cpu->cycles + cpu->io_cycles + cpu->native_call_cyc;
    if (cpu->run_end <= now) return 0u;
    const uint64_t rem = cpu->run_end - now;
    const uint64_t keep = 2u * (rem / 126u) + 4u;
    if (rem <= keep) return 0u;
    return (rem - keep) > 0xFFFFFFFFu ? 0xFFFFFFFFu : (uint32_t)(rem - keep);
}

/* The low word of a data register, and a write of only the low word. */
static inline uint16_t nat_dw(const m68k_t *cpu, unsigned n) {
    return (uint16_t)cpu->d[n];
}
static inline void nat_set_dw(m68k_t *cpu, unsigned n, uint16_t v) {
    cpu->d[n] = (cpu->d[n] & 0xFFFF0000u) | v;
}

/*
 * Register values as the 68000 leaves them: a byte or word operation
 * replaces only the low byte or word of a data register.
 */
static inline uint32_t nat_with_w(uint32_t reg, uint16_t v) {
    return (reg & 0xFFFF0000u) | v;
}
static inline uint32_t nat_with_b(uint32_t reg, uint8_t v) {
    return (reg & 0xFFFFFF00u) | v;
}

/*
 * Condition codes (CCR, the low 5 bits of SR) as an instruction leaves
 * them. A native routine sets the CCR its original leaves on each path from
 * the last instructions that write it (tools/host_ref/m68k/ccr_use.py found callers
 * that may read it).
 */
enum { NAT_C = 0x01u, NAT_V = 0x02u, NAT_Z = 0x04u, NAT_N = 0x08u, NAT_X = 0x10u };

/*
 * Bit `from` of v as the flag at bit `to` (from >= to), by an unsigned
 * shift. Written as a test of the bit ("(v & 0x8000u) ? NAT_N : 0u"), GCC
 * sign-extends and shifts right arithmetically by 12 or 14 instead, which
 * on the SH-2 is a call into libgcc that shifts one bit at a time; a
 * logical shift is two to four inline instructions (EXP-0095).
 */
#define NAT_BIT(v, from, to) ((((uint32_t)(v)) >> ((from) - (to))) & (1u << (to)))

static inline unsigned nat_ccr(const m68k_t *cpu) {
    return cpu->sr & 0x1Fu;
}
static inline void nat_set_ccr(m68k_t *cpu, unsigned ccr) {
    cpu->sr = (uint16_t)((cpu->sr & 0xFFE0u) | (ccr & 0x1Fu));
}
/* MOVE, TST, AND, OR, EOR, CLR: N and Z of the result, V and C clear. */
static inline unsigned nat_ccr_nz8(uint8_t r) {
    return NAT_BIT(r, 7, 3) | (r == 0u ? NAT_Z : 0u);
}
static inline unsigned nat_ccr_nz16(uint16_t r) {
    return NAT_BIT(r, 15, 3) | (r == 0u ? NAT_Z : 0u);
}
static inline unsigned nat_ccr_nz32(uint32_t r) {
    return NAT_BIT(r, 31, 3) | (r == 0u ? NAT_Z : 0u);
}
/* CMP a - b (word, long): N Z V C; X is not touched. */
static inline unsigned nat_ccr_cmp16(uint16_t a, uint16_t b) {
    const uint16_t r = (uint16_t)(a - b);
    return nat_ccr_nz16(r) | NAT_BIT((a ^ b) & (a ^ r), 15, 1) | (b > a ? NAT_C : 0u);
}
static inline unsigned nat_ccr_cmp32(uint32_t a, uint32_t b) {
    const uint32_t r = a - b;
    return nat_ccr_nz32(r) | NAT_BIT((a ^ b) & (a ^ r), 31, 1) | (b > a ? NAT_C : 0u);
}
/* SUB/SUBQ a - b: N Z V C, and X = C. */
static inline unsigned nat_ccr_sub16(uint16_t a, uint16_t b) {
    const unsigned f = nat_ccr_cmp16(a, b);
    return f | ((f & NAT_C) << 4);
}
static inline unsigned nat_ccr_sub8(uint8_t a, uint8_t b) {
    const uint8_t r = (uint8_t)(a - b);
    const unsigned c = b > a ? (NAT_C | NAT_X) : 0u;
    return nat_ccr_nz8(r) | NAT_BIT((a ^ b) & (a ^ r), 7, 1) | c;
}
/* ADD/ADDQ/ADDI a + b: N Z V C, and X = C. */
static inline unsigned nat_ccr_add16(uint16_t a, uint16_t b) {
    const uint16_t r = (uint16_t)(a + b);
    const unsigned c = ((uint32_t)a + b > 0xFFFFu) ? (NAT_C | NAT_X) : 0u;
    return nat_ccr_nz16(r) | NAT_BIT(~(a ^ b) & (a ^ r), 15, 1) | c;
}

/* A 16-bit index register value as the 68000 adds it: sign-extended. */
static inline uint32_t nat_sx16(uint16_t v) {
    return (uint32_t)(int32_t)(int16_t)v;
}

#endif
