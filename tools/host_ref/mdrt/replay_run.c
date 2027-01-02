/*
 * Function replay harness (EXP-0036, EXP-0043): replay captured routine
 * entries on the interpreter (the reference) and on a candidate, and report
 * differences.
 *
 * Usage: replay_run ROM CAPTURES {aot|fault|native}
 *   aot    the translated code (m68k_aot_run), with the interpreter for
 *          anything it leaves, as the runtime runs it
 *   fault  aot with one work RAM byte flipped at the end (a harness check)
 *   native the second game's native routine for the captured entry
 *          (tools/host_ref/sor2_lifted_seed/sor2), called as the runtime calls it at a BSR/JSR.
 *          Compared as native_mask below says: its cycles against the
 *          reference's without bus refresh delays, and work RAM except the
 *          reference's return address slots.
 *
 * aot and fault need the generated translation unit (tools/host_ref/mdrt/replay.sh)
 * unless REPLAY_NO_AOT is defined; native needs MDRT_NATIVE_SOR2 and the
 * tools/host_ref/sor2_lifted_seed/sor2 sources. Define REPLAY_NO_MAIN to include only the
 * reference and the comparison.
 */
#include <string.h>

#include "m68k.h"
#include "replay.h"

/* The Mega Drive bus refresh period and master clocks per CPU cycle. */
enum { REPLAY_REFRESH_PERIOD = 128, REPLAY_MCLK_PER_CPU = 7 };

typedef struct {
    replay_result_t *out;
    bool bad; /* an unsupported read, or too many writes to log */
} replay_bus_t;

/*
 * Only accesses the CPU's fast ROM and work RAM paths do not serve land
 * here: device reads and writes outside work RAM. Both go into one sequence
 * (writes[], `read` set for a read), compared in order, so a candidate that
 * reads a port before writing its select line differs. By default a device
 * read makes the replay unsupported. With replay_device_reads set (the
 * native candidates, EXP-0045, task 7), it is answered with a synthetic
 * value made from replay_read_seed (the capture number), the address and
 * the read's place among the capture's reads, the same for the reference and
 * a candidate that reads the same way, so every capture sees other port
 * values (pad buttons). In one capture of four (seed % 4 == 3) the first
 * eight reads return the same value, from the seed alone, in bits 0-5: a
 * pad's two reads are then equal, the case the pad routine leaves to the
 * interpreter ($001A0C); later reads vary again, so a loop that waits for
 * a device bit (the sound driver's) still ends.
 *
 * REPLAY_Z80_FREE=1 (EXP-0049 stage D) answers reads of the Z80's busy
 * flag ($A01FFD, bit 7) as clear, as the bus model does at run time: with
 * random answers the sound driver retries about every other YM2612 write,
 * and a native routine hands its rest to the 68000 code there, so its long
 * paths would rarely be replayed natively.
 *
 * replay_stuck (SoR3's @stuck): in every second capture a read from some place on, one of the
 * first 16, gets that read's answer for good, so that a wait for a device times out.
 *
 * replay_pad6 (SoR3's @pad6): in every fourth capture the first reads answer like a pad with six
 * buttons: reads 2 and 3 as reads 0 and 1, and read 5 with bits 0-3 clear in every second of them.
 */
bool replay_device_reads;
uint32_t replay_read_seed;
uint32_t replay_read_base;
bool replay_export_console;
static bool replay_z80_free, replay_stuck, replay_pad6;
static uint32_t replay_read(void *ctx, uint32_t addr, uint8_t size) {
    replay_bus_t *bus = ctx;
    if (!replay_device_reads ||
        bus->out->write_count >= sizeof(bus->out->writes) / sizeof(bus->out->writes[0])) {
        bus->bad = true;
        return 0u;
    }
    const uint32_t index = replay_read_base + bus->out->read_count++;
    const uint32_t value = replay_device_value(addr, size, index);
    bus->out->writes[bus->out->write_count++] =
        (replay_write_t){ addr & 0x00FFFFFFu, value, size, 1u };
    return value;
}

uint32_t replay_device_value(uint32_t addr, uint8_t size, uint32_t index) {
    uint32_t value;
    const uint32_t stuck = replay_read_seed / 2u % 16u;
    const bool pad6 = replay_pad6 && replay_read_seed % 4u == 1u;
    const bool pad6_low = pad6 && replay_read_seed % 8u == 1u && index == 5u;
    if (pad6 && (index == 2u || index == 3u)) index -= 2u;
    if (replay_stuck && replay_read_seed % 2u == 1u && index > stuck) index = stuck;
    if (replay_read_seed % 4u == 3u && index < 8u) {
        value = (replay_read_seed * 2654435761u >> 7) & 0x3Fu;
        value |= value << 8;
        value |= value << 16;
    } else {
        uint32_t h = replay_read_seed * 0x9E3779B1u ^ (addr & 0x00FFFFFFu) * 2654435761u ^
                     index * 40503u;
        h ^= h >> 15;
        h *= 0x85EBCA77u;
        h ^= h >> 13;
        value = h;
    }
    if (pad6_low) value &= ~0xFu;
    if (size == 1u) value &= 0xFFu;
    else if (size == 2u) value &= 0xFFFFu;
    if (replay_z80_free && size == 1u && (addr & 0x00FFFFFFu) == 0x00A01FFDu) value &= 0x7Fu;
    /* The version register's bit 7: an export console (the US build's). */
    if (replay_export_console && size == 1u && (addr & 0x00FFFFFFu) == 0x00A10001u) value |= 0x80u;
    return value;
}
static uint8_t replay_read8(void *ctx, uint32_t addr) {
    return (uint8_t)replay_read(ctx, addr, 1u);
}
static uint16_t replay_read16(void *ctx, uint32_t addr) {
    return (uint16_t)replay_read(ctx, addr, 2u);
}
static uint32_t replay_read32(void *ctx, uint32_t addr) {
    return replay_read(ctx, addr, 4u);
}
static void replay_log(void *ctx, uint32_t addr, uint32_t value, uint8_t size) {
    replay_bus_t *bus = ctx;
    if (bus->out->write_count >= sizeof(bus->out->writes) / sizeof(bus->out->writes[0])) {
        bus->bad = true;
        return;
    }
    bus->out->writes[bus->out->write_count++] =
        (replay_write_t){ addr & 0x00FFFFFFu, value, size, 0u };
}
static void replay_write8(void *ctx, uint32_t addr, uint8_t val) { replay_log(ctx, addr, val, 1u); }
static void replay_write16(void *ctx, uint32_t addr, uint16_t val) { replay_log(ctx, addr, val, 2u); }
static void replay_write32(void *ctx, uint32_t addr, uint32_t val) { replay_log(ctx, addr, val, 4u); }

static uint32_t replay_wram32(const uint8_t *wram, uint32_t addr) {
    uint32_t v = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        v = (v << 8) | wram[(addr + i) & 0xFFFFu];
    }
    return v;
}

static bool replay_in_wram(uint32_t addr) {
    return (addr & 0x00FFFFFFu) >= 0xE00000u;
}

/* Copy `in` to out->end and set up a CPU over that copy. */
static void replay_begin(m68k_t *cpu, replay_bus_t *bus, const uint8_t *rom, uint32_t rom_size,
                         const replay_state_t *in, replay_result_t *out) {
    out->end = *in;
    out->cycles = 0u;
    out->delay_cycles = 0u;
    out->write_count = 0u;
    out->read_count = 0u;
    out->supported = false;
    memset(out->ret_slots, 0, sizeof(out->ret_slots));
    bus->out = out;
    bus->bad = false;

    m68k_bus_t b = { 0 };
    b.read8 = replay_read8;
    b.read16 = replay_read16;
    b.read32 = replay_read32;
    b.write8 = replay_write8;
    b.write16 = replay_write16;
    b.write32 = replay_write32;
    b.bus_ctx = bus;
    b.fast_rom = rom;
    b.fast_rom_size = rom_size;
    b.fast_wram = out->end.wram;
    m68k_init(cpu, &b);
    memcpy(cpu->d, in->d, sizeof(cpu->d));
    memcpy(cpu->a, in->a, sizeof(cpu->a));
    cpu->sr = in->sr;
    cpu->ssp = in->a[7];
    cpu->usp = in->a[7];
    cpu->pc = in->pc;
    cpu->irq_on_run_only = true;
    cpu->refresh_period = REPLAY_REFRESH_PERIOD;
    cpu->refresh_at = REPLAY_REFRESH_PERIOD;
    cpu->refresh_adjusted_at = UINT64_MAX;
    cpu->subcycle_units = REPLAY_MCLK_PER_CPU;
}

static void replay_end(const m68k_t *cpu, replay_result_t *out) {
    memcpy(out->end.d, cpu->d, sizeof(out->end.d));
    memcpy(out->end.a, cpu->a, sizeof(out->end.a));
    out->end.sr = cpu->sr;
    out->end.pc = cpu->pc & 0x00FFFFFFu;
    out->cycles = cpu->cycles;
    out->delay_cycles = cpu->delay_cycles_total;
}

static void replay_mark_slot(replay_result_t *out, uint32_t at) {
    for (uint32_t i = 0u; i < 4u; i++) {
        const uint32_t o = (at + i) & 0xFFFFu;
        out->ret_slots[o >> 3] |= (uint8_t)(1u << (o & 7u));
    }
}

uint32_t replay_stop_pc;
uint32_t replay_stop_pc2;
bool replay_stopped;
bool replay_wait_through;
uint32_t replay_frame = 4u;
uint32_t replay_wait_flag;
uint32_t replay_wait_clear;
uint8_t replay_wait_clear_mask;
uint32_t replay_waits;
/* With replay_wait_through, called at each wait with the replay's work RAM
 * (NULL: none): more of what VBlank does there, set by the caller (SoR2's
 * player tile sends, sor2_parity --through-tiles). Declared by its user,
 * so that replay.h, part of the capture cache's key, stays the same. */
void (*replay_wait_hook)(uint8_t *wram);

void replay_reference(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                      uint32_t max_insns, replay_result_t *out) {
    static m68k_t cpu;
    replay_stopped = false;
    replay_waits = 0u;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    if (!replay_in_wram(in->a[7])) {
        return;
    }
    const uint32_t ret = replay_wram32(in->wram, in->a[7] + replay_frame - 4u) & 0x00FFFFFFu;
    const uint32_t sp = in->a[7] + replay_frame;
    out->stack_low = in->a[7];
    replay_mark_slot(out, in->a[7] + replay_frame - 4u);
    for (uint32_t n = 0u; n < max_insns; n++) {
        /* A BSR or JSR: the slot its push filled (no native table here). */
        const uint32_t pc = cpu.pc & 0x00FFFFFFu;
        const uint16_t op = pc + 1u < rom_size ? (uint16_t)((rom[pc] << 8) | rom[pc + 1u]) : 0u;
        const bool call = (op & 0xFF00u) == 0x6100u || (op & 0xFFC0u) == 0x4E80u;
        const uint32_t a7 = cpu.a[7];
        (void)m68k_step(&cpu);
        if (call && cpu.a[7] == a7 - 4u) replay_mark_slot(out, cpu.a[7]);
        if (cpu.faulted || bus.bad) {
            if (cpu.a[7] < out->stack_low) out->stack_low = cpu.a[7];
            break;
        }
        if ((cpu.pc & 0x00FFFFFFu) == ret && cpu.a[7] == sp) {
            /* The return's A7 is above the entry's, except for a routine
             * entered with A7 = $FFFFFFFC (a main-loop mode handler): it
             * wraps to 0 there and must not count as the lowest. */
            out->supported = true;
            break;
        }
        if (cpu.a[7] < out->stack_low) out->stack_low = cpu.a[7];
        if ((replay_stop_pc != 0u && (cpu.pc & 0x00FFFFFFu) == replay_stop_pc) ||
            (replay_stop_pc2 != 0u && (cpu.pc & 0x00FFFFFFu) == replay_stop_pc2)) {
            if (replay_wait_through) {
                /* As if VBlank came and did nothing but end the wait. */
                out->end.wram[replay_wait_flag & 0xFFFFu] = 0u;
                if (replay_wait_clear != 0u) {
                    out->end.wram[replay_wait_clear & 0xFFFFu] &= (uint8_t)~replay_wait_clear_mask;
                }
                if (replay_wait_hook != NULL) replay_wait_hook(out->end.wram);
                replay_waits++;
                continue;
            }
            out->supported = true;
            replay_stopped = true;
            break;
        }
    }
    replay_end(&cpu, out);
}

unsigned replay_compare(const replay_result_t *ref, const replay_result_t *got) {
    unsigned mask = 0u;
    if (memcmp(ref->end.d, got->end.d, sizeof(ref->end.d)) != 0 ||
        memcmp(ref->end.a, got->end.a, sizeof(ref->end.a)) != 0 ||
        ref->end.pc != got->end.pc || ref->supported != got->supported) {
        mask |= 1u;
    }
    if (ref->end.sr != got->end.sr) {
        mask |= 2u;
    }
    if (memcmp(ref->end.wram, got->end.wram, sizeof(ref->end.wram)) != 0) {
        mask |= 4u;
    }
    if (ref->cycles != got->cycles) {
        mask |= 8u;
    }
    bool writes_equal = ref->write_count == got->write_count;
    for (uint32_t i = 0u; writes_equal && i < ref->write_count; i++) {
        const replay_write_t *x = &ref->writes[i];
        const replay_write_t *y = &got->writes[i];
        writes_equal = x->addr == y->addr && x->value == y->value && x->size == y->size &&
                       x->read == y->read;
    }
    if (!writes_equal) {
        mask |= 16u;
    }
    return mask;
}

/*
 * Pokes (EXP-0046): changes applied to every capture before the reference
 * and the candidate run it, to take paths the route never took. A list of
 * specs separated by spaces, each `[aN+]HEX=VALUE` (store) or
 * `[aN+]HEX|=VALUE` (OR): work RAM at offset HEX (its low 16 bits), or at
 * HEX past the capture's register AN, which must point into work RAM; VALUE
 * is hex and its digit count sets the size (2 byte, 4 word, 8 long), stored
 * big-endian. `dN=VALUE` (EXP-0049 stage D) sets data register DN's low
 * byte, low word or all of it the same way. Returns the number of pokes
 * applied, or -1 for a malformed list (nothing is changed then).
 */
static int replay_hex(const char **s, uint32_t *out, unsigned *digits) {
    uint32_t v = 0u;
    unsigned n = 0u;
    for (;; (*s)++, n++) {
        const char c = **s;
        unsigned d;
        if (c >= '0' && c <= '9') d = (unsigned)(c - '0');
        else if (c >= 'a' && c <= 'f') d = (unsigned)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F') d = (unsigned)(c - 'A' + 10);
        else break;
        if (n == 8u) return -1;
        v = (v << 4) | d;
    }
    *out = v;
    *digits = n;
    return n != 0u ? 0 : -1;
}

static int replay_poke_pass(const char *spec, replay_state_t *st, bool apply) {
    int count = 0;
    const char *s = spec;
    while (*s != '\0') {
        if (*s == ' ') {
            s++;
            continue;
        }
        if ((s[0] == 'd' || s[0] == 'D') && s[1] >= '0' && s[1] <= '7' && s[2] == '=') {
            const unsigned n = (unsigned)(s[1] - '0');
            uint32_t value;
            unsigned digits;
            s += 3;
            if (replay_hex(&s, &value, &digits) != 0) return -1;
            if (digits != 2u && digits != 4u && digits != 8u) return -1;
            if (*s != '\0' && *s != ' ') return -1;
            if (apply) {
                const uint32_t mask = digits == 2u ? 0xFFu : digits == 4u ? 0xFFFFu : 0xFFFFFFFFu;
                st->d[n] = (st->d[n] & ~mask) | (value & mask);
            }
            count++;
            continue;
        }
        uint32_t base = 0u;
        if ((s[0] == 'a' || s[0] == 'A') && s[1] >= '0' && s[1] <= '7' && s[2] == '+') {
            base = st->a[s[1] - '0'];
            s += 3;
        }
        uint32_t offset;
        uint32_t value;
        unsigned digits;
        if (replay_hex(&s, &offset, &digits) != 0) return -1;
        bool or_mode = false;
        if (s[0] == '|' && s[1] == '=') {
            or_mode = true;
            s += 2;
        } else if (s[0] == '=') {
            s += 1;
        } else {
            return -1;
        }
        if (replay_hex(&s, &value, &digits) != 0) return -1;
        if (digits != 2u && digits != 4u && digits != 8u) return -1;
        if (*s != '\0' && *s != ' ') return -1;
        const uint32_t addr = base + offset;
        if (!replay_in_wram(addr) && base != 0u) return -1;
        if (apply) {
            const unsigned size = digits / 2u;
            for (unsigned i = 0u; i < size; i++) {
                const uint32_t at = (addr + i) & 0xFFFFu;
                const uint8_t byte = (uint8_t)(value >> (8u * (size - 1u - i)));
                st->wram[at] = or_mode ? (uint8_t)(st->wram[at] | byte) : byte;
            }
        }
        count++;
    }
    return count;
}

/* Unused when a tool includes this file for its helpers only. */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((unused))
#endif
static int replay_poke(const char *spec, replay_state_t *st) {
    if (replay_poke_pass(spec, st, false) < 0) return -1;
    return replay_poke_pass(spec, st, true);
}

#ifndef REPLAY_NO_MAIN
#include <stdio.h>
#include <stdlib.h>

enum { REPLAY_MAX_INSNS = 10000000 };
static uint64_t g_insns;     /* candidate instructions in all */
static uint64_t g_stepped;   /* of those, run by the interpreter */

#ifndef REPLAY_NO_AOT
extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);

/*
 * The candidate returns here instead of to its caller. Translated code keeps
 * running across a return into the caller's block when both are in one
 * region, so it must not see the real return address. No block starts here.
 */
#define REPLAY_SENTINEL 0x00FFFFFEu

static void candidate_aot(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                          replay_result_t *out) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    m68k_set_aot(&cpu, m68k_aot_run);
    if (!replay_in_wram(in->a[7])) {
        return;
    }
    uint8_t *slot = out->end.wram;
    const uint32_t at = in->a[7] & 0xFFFFu;
    const uint32_t ret = replay_wram32(in->wram, in->a[7]) & 0x00FFFFFFu;
    const uint32_t sp = in->a[7] + 4u;
    for (uint32_t i = 0u; i < 4u; i++) {
        slot[(at + i) & 0xFFFFu] = (uint8_t)(REPLAY_SENTINEL >> (24u - 8u * i));
    }
    while (!cpu.faulted && !bus.bad && cpu.instructions < REPLAY_MAX_INSNS) {
        if ((cpu.pc & 0x00FFFFFFu) == REPLAY_SENTINEL && cpu.a[7] == sp) {
            out->supported = true;
            break;
        }
        if (cpu.aot_run(&cpu, UINT32_C(1) << 24) == 0u) {
            const uint64_t before = cpu.instructions;
            (void)m68k_step(&cpu);
            g_stepped += cpu.instructions - before;
        }
    }
    g_insns += cpu.instructions;
    replay_end(&cpu, out);
    if (out->supported) {
        out->end.pc = ret;
        if (replay_wram32(slot, at) == REPLAY_SENTINEL) {
            for (uint32_t i = 0u; i < 4u; i++) {
                slot[(at + i) & 0xFFFFu] = in->wram[(at + i) & 0xFFFFu];
            }
        }
    }
}

static void candidate_fault(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                            replay_result_t *out) {
    candidate_aot(rom, rom_size, in, out);
    out->end.wram[0] ^= 0x01u;
}
#endif

#ifdef MDRT_NATIVE_SOR2
#include "sor2/sor2.h"

static const m68k_native_entry_t *g_native;  /* the entry of the current capture */
static uint64_t g_native_cycles;             /* its estimate, call and RTS excluded */
/* REPLAY_RUN_CYCLES (EXP-0100): the run's end after the call, unlimited by default. */
static uint64_t replay_run_cycles = UINT64_MAX / 2u;
static size_t g_handed_off;                  /* captures where it ran 68000 code (m68k_call) */
static size_t g_declined;                    /* captures where it handed itself back */
static size_t g_handoffs;                    /* captures where it handed the rest off (EXP-0060) */

static const m68k_native_entry_t *native_entry(uint32_t pc) {
    for (uint32_t i = 0u; i < sor2_native_count; i++) {
        if (sor2_natives[i].pc == pc) return &sor2_natives[i];
    }
    return NULL;
}

/* As the runtime runs it at a BSR or JSR: the routine, then an RTS. */
static void candidate_native(const uint8_t *rom, uint32_t rom_size, const replay_state_t *in,
                             replay_result_t *out) {
    static m68k_t cpu;
    replay_bus_t bus;
    replay_begin(&cpu, &bus, rom, rom_size, in, out);
    g_native = native_entry(in->pc);
    if (g_native == NULL || !replay_in_wram(in->a[7])) {
        return;
    }
    /* Calls it makes on the interpreter (m68k_call) reach natives as at run time. */
    m68k_set_natives(&cpu, sor2_natives, sor2_native_count);
    /*
     * The hook calls a native routine with A7 where the caller had it (the
     * return address not pushed): take the capture's return address off.
     */
    const uint32_t ret = replay_wram32(in->wram, in->a[7]);
    cpu.a[7] += 4u;
    cpu.pc = ret;
    /*
     * Its cycles: the time 68000 code it ran took (m68k_call leaves the
     * present advanced), what it returns, and the time it passed to the bus
     * (nat_spend). It may hand itself back as the hook allows (nat_decline).
     */
    cpu.native_decline_pc = in->pc;
    /*
     * EXP-0100: the run's end a long routine stops before (nat_body_budget):
     * REPLAY_RUN_CYCLES after the call's start, none by default.
     */
    cpu.run_end = cpu.cycles + replay_run_cycles;
    cpu.native_call_cyc = 0u;
    const uint32_t body = g_native->fn(&cpu); /* NAT_RTS_RAN: modulo 2^32 */
    cpu.native_decline_pc = 0u;
    if (cpu.native_declined) {
        /* As the hook then does: the call as the 68000 makes it, on the interpreter. */
        g_declined++;
        if (cpu.instructions != 0u || cpu.cycles != 0u || cpu.io_cycles != 0u) bus.bad = true;
        cpu.a[7] -= 4u;
        cpu.pc = in->pc;
        for (uint32_t n = 0u; n < REPLAY_MAX_INSNS && !cpu.faulted && !bus.bad; n++) {
            (void)m68k_step(&cpu);
            if ((cpu.pc & 0x00FFFFFFu) == ret && cpu.a[7] == in->a[7] + 4u) break;
        }
        replay_end(&cpu, out); /* main takes its refresh delays off, as the reference's */
        out->supported = !bus.bad && !cpu.faulted && (cpu.pc & 0x00FFFFFFu) == ret;
        return;
    }
    if (cpu.native_handoff_pc != 0u && !cpu.faulted) {
        /*
         * Handed the rest off part way (EXP-0060), as the hook then does: the
         * return address in its slot, the rest on the interpreter.
         */
        g_handoffs++;
        const uint32_t pc = cpu.native_handoff_pc;
        cpu.native_handoff_pc = 0u;
        cpu.cycles += (uint32_t)(body + cpu.io_cycles);
        cpu.io_cycles = 0u;
        const uint32_t slot = in->a[7]; /* A7 at the call (+ 4 here), less 4 */
        for (uint32_t i = 0u; i < 4u; i++) {
            cpu.bus.fast_wram[(slot + i) & 0xFFFFu] = (uint8_t)(ret >> (24u - 8u * i));
        }
        cpu.pc = pc;
        for (uint32_t n = 0u; n < REPLAY_MAX_INSNS && !cpu.faulted && !bus.bad; n++) {
            (void)m68k_step(&cpu);
            if ((cpu.pc & 0x00FFFFFFu) == ret && cpu.a[7] == in->a[7] + 4u) break;
        }
        replay_end(&cpu, out);
        out->supported = !bus.bad && !cpu.faulted && (cpu.pc & 0x00FFFFFFu) == ret;
        return;
    }
    g_handed_off += cpu.instructions != 0u;
    g_native_cycles = (uint32_t)(body + cpu.io_cycles + 16u);
    cpu.io_cycles = 0u;
    cpu.cycles += g_native_cycles;
    replay_end(&cpu, out);
    out->supported = !bus.bad && !cpu.faulted;
}
#endif

static uint8_t *read_rom(const char *path, size_t *out_size) {
    const size_t max = 4u * 1024u * 1024u;
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        perror(path);
        return NULL;
    }
    uint8_t *buf = malloc(max);
    size_t n = buf != NULL ? fread(buf, 1, max, fp) : 0u;
    if (buf == NULL || ferror(fp) || n == 0u || (n == max && fgetc(fp) != EOF)) {
        fprintf(stderr, "%s: cannot read a ROM of at most %zu bytes\n", path, max);
        free(buf);
        fclose(fp);
        return NULL;
    }
    fclose(fp);
    *out_size = n;
    return buf;
}

/*
 * Native candidate (task 7 of the native rewrite). Every register, SR,
 * work RAM, the sequence of bus writes and device reads, and the cycles are
 * compared. Cycles: the native routine's time (what it returns and what it
 * passed to the bus) is held to the reference's less its bus refresh delays
 * (the hook charges those). Work RAM: everything, except the 4-byte slots
 * below the reference's exit A7 where its BSRs and JSRs pushed a return
 * address, and its entry slot: a native routine calling native routines as
 * C functions pushes no return address, and m68k_call puts its sentinel
 * where the original put one. Saved registers and other data the original
 * leaves below A7 are compared: the native writes them as the original
 * does. Returns whether a masked slot differed (counted, not a failure).
 */
static bool native_mask(const replay_result_t *ref, replay_result_t *got) {
    bool differed = false;
    for (uint32_t at = ref->stack_low; at < ref->end.a[7]; at++) {
        const uint32_t i = at & 0xFFFFu;
        if ((ref->ret_slots[i >> 3] & (1u << (i & 7u))) == 0u) continue;
        differed |= got->end.wram[i] != ref->end.wram[i];
        got->end.wram[i] = ref->end.wram[i];
    }
    return differed;
}

int main(int argc, char **argv) {
    replay_candidate_fn candidate = NULL;
    bool native = false;
#ifndef REPLAY_NO_AOT
    if (argc == 4 && strcmp(argv[3], "aot") == 0) {
        candidate = candidate_aot;
    } else if (argc == 4 && strcmp(argv[3], "fault") == 0) {
        candidate = candidate_fault;
    }
#endif
#ifdef MDRT_NATIVE_SOR2
    if (argc == 4 && strcmp(argv[3], "native") == 0) {
        candidate = candidate_native;
        native = true;
        replay_device_reads = true;
    }
#endif
    if (candidate == NULL) {
        fprintf(stderr, "Usage: %s ROM CAPTURES {aot|fault|native} (as built)\n", argv[0]);
        return 2;
    }
    size_t rom_size = 0u;
    uint8_t *rom = read_rom(argv[1], &rom_size);
    if (rom == NULL) {
        return 2;
    }
    FILE *caps = fopen(argv[2], "rb");
    if (caps == NULL) {
        perror(argv[2]);
        free(rom);
        return 2;
    }
    static replay_state_t in;
    static replay_result_t ref;
    static replay_result_t got;
    size_t count = 0u;
    size_t unsupported = 0u;
    size_t different = 0u;
    size_t got_bytes;
    /* Where the captures fall, and how close the native cycle estimate is. */
    unsigned first_frame = UINT32_MAX;
    unsigned last_frame = 0u;
    size_t in_busy[2] = { 0u, 0u };
    size_t cycles_exact = 0u;
    size_t cycles_missed = 0u;
    uint64_t cycles_abs_error = 0u;
    uint64_t cycles_max_error = 0u;
    uint64_t ref_insn_cycles = 0u;
    replay_z80_free = getenv("REPLAY_Z80_FREE") != NULL && strcmp(getenv("REPLAY_Z80_FREE"), "1") == 0;
    if (getenv("REPLAY_RUN_CYCLES") != NULL) {
        replay_run_cycles = strtoull(getenv("REPLAY_RUN_CYCLES"), NULL, 10);
    }
    const char *pokes = getenv("REPLAY_POKE");
    if (pokes != NULL && *pokes != '\0') {
        printf("pokes %s\n", pokes);
    }

    size_t slots_differ = 0u;
    while ((got_bytes = fread(&in, 1, sizeof(in), caps)) == sizeof(in)) {
        if (pokes != NULL && replay_poke(pokes, &in) < 0) {
            fprintf(stderr, "REPLAY_POKE: malformed list: %s\n", pokes);
            fclose(caps);
            free(rom);
            return 2;
        }
        if (in.frame < first_frame) first_frame = in.frame;
        if (in.frame > last_frame) last_frame = in.frame;
        if (in.frame >= 2400u && in.frame <= 3600u) in_busy[0]++;
        if (in.frame >= 8400u && in.frame <= 9300u) in_busy[1]++;
        replay_read_seed = (uint32_t)count;
        replay_reference(rom, (uint32_t)rom_size, &in, REPLAY_MAX_INSNS, &ref);
        if (!ref.supported) {
            if (unsupported < 5u) {
                printf("unsupported capture %zu frame %u: reference stopped at PC %06X after %u bus accesses (%u reads)\n",
                       count, (unsigned)in.frame, (unsigned)ref.end.pc, (unsigned)ref.write_count,
                       (unsigned)ref.read_count);
            }
            unsupported++;
        } else {
            candidate(rom, (uint32_t)rom_size, &in, &got);
            if (native) {
                /* The reference's own time: the routine and its RTS, no refresh. */
                const uint64_t want = ref.cycles - ref.delay_cycles;
                /* Less the refresh delays it charged itself (nat_spend, EXP-0063). */
                const uint64_t have = got.cycles - got.delay_cycles;
                const uint64_t error = want > have ? want - have : have - want;
                cycles_exact += error == 0u;
                if (error != 0u && ++cycles_missed <= 5u) {
                    /* The first few misses, for finding the path. */
                    printf("cycles capture %zu frame %u reference %llu native %llu\n", count,
                           (unsigned)in.frame, (unsigned long long)want, (unsigned long long)have);
                }
                cycles_abs_error += error;
                if (error > cycles_max_error) cycles_max_error = error;
                ref_insn_cycles += want;
                slots_differ += native_mask(&ref, &got);
                /* A cycle miss fails the capture (mask 8). */
                got.cycles = have + ref.delay_cycles;
            }
            unsigned mask = replay_compare(&ref, &got);
            if (mask != 0u) {
                printf("capture %zu frame %u mask %u\n", count, (unsigned)in.frame, mask);
                if ((mask & 4u) != 0u && different < 5u) {
                    /* The first few work RAM bytes that differ, for finding the cause. */
                    unsigned shown = 0u;
                    for (uint32_t i = 0u; i < 0x10000u && shown < 8u; i++) {
                        if (ref.end.wram[i] == got.end.wram[i]) continue;
                        printf("  wram %04X reference %02X candidate %02X (entry A7 %06X exit A7 %06X)\n",
                               (unsigned)i, ref.end.wram[i], got.end.wram[i], (unsigned)(in.a[7] & 0xFFFFFFu),
                               (unsigned)(ref.end.a[7] & 0xFFFFFFu));
                        shown++;
                    }
                }
                different++;
            }
        }
        count++;
    }
    const bool bad_file = ferror(caps) || got_bytes != 0u;
    fclose(caps);
    free(rom);
    if (bad_file) {
        fprintf(stderr, "%s: read error or a partial capture record\n", argv[2]);
        return 2;
    }
    if (native) {
        const size_t compared = count - unsupported;
        printf("candidate native frames %u-%u, %zu in 2400-3600, %zu in 8400-9300\n",
               count != 0u ? first_frame : 0u, last_frame, in_busy[0], in_busy[1]);
        printf("cycles exact %zu of %zu, mean abs error %.2f, max error %llu, reference mean %.1f\n",
               cycles_exact, compared,
               compared != 0u ? (double)cycles_abs_error / (double)compared : 0.0,
               (unsigned long long)cycles_max_error,
               compared != 0u ? (double)ref_insn_cycles / (double)compared : 0.0);
        printf("return address slots (not compared) differed in %zu\n", slots_differ);
#ifdef MDRT_NATIVE_SOR2
        printf("captures that ran 68000 code through m68k_call: %zu, handed back at entry: %zu, "
               "handed off part way: %zu\n", g_handed_off, g_declined, g_handoffs);
#endif
    } else {
        printf("candidate %s insns %llu interpreted %llu\n", argv[3],
               (unsigned long long)g_insns, (unsigned long long)g_stepped);
    }
    printf("captures %zu unsupported %zu different %zu\n", count, unsupported, different);
    return different > 0u ? 1 : 0;
}
#endif
