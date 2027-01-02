/*
 * Host parity of one lifted row of SoR3 against the original 68000 code (M4.2d). Host only:
 * links the 68000 interpreter as the reference, never the Saturn build. Run it through
 * tools/decomp/sor3_parity.py; docs/m4.2-lifting-guide.md says what a spec can ask.
 *
 * Usage: sor3_parity ROW ENTRY ROM PACKS WHOLE RAN CAPTURES... [options]
 *   ROW       names the spec (tests/parity/sor3/ROW.c); ENTRY its address in this edition
 *   PACKS     US.PAK, JP.PAK or EU.PAK, whose edition is the run's; WHOLE its *_ALL.PAK
 *   RAN       written: the instructions and computed jumps that replays which passed ran
 *   CAPTURES  files of replay_state_t records at ENTRY (capture_set.c)
 * Options:
 *   --try FILE SPEC   more replays: chosen values in up to TRY_CAPTURES states of FILE ("-": the
 *                     CAPTURES), whose entry can be another row's (see set_up())
 *   --returns R,..    registers that callers read: D0.b D0.w D0 A1 or a flag X N Z V C
 *   --unread R,..     registers that a caller seems to read and does not use
 *   --number PC HEX   the instruction at PC with the USA's number in it: some replay must end
 *                     otherwise with it, or a C that forgot this edition's number would pass
 *   --fixed PC        the run does not change what the instruction at PC reads or writes back
 *   --dead LO HI      work RAM bytes left out of the comparison
 *   --waits N         run through N frame waits; the next one ends both sides (default 8)
 *   --leaves An       the routine ends with JMP (An) to where An pointed at its entry
 *   --interrupt       an interrupt handler: ends with RTE
 *   --stuck           in every second replay a device gives one answer for good from some read on
 *   --unreplayable    captures that the reference cannot replay are left out (at least half
 *                     must be left)
 *   --faults ADDR     in some states the original runs off into no code after ADDR, a fault of its
 *                     own: there the C must stop with SOR3_STOP_FAULT, and some replay must show it
 *   --late            open no pack: every byte comes through the four slots of the late reads
 *
 * Each replay runs the cartridge's routine on the interpreter and the lifted C from the same
 * state. Both must leave the same work RAM (but for the stack below the entry), make the same
 * device accesses in the same order, end the same way (return, one return address dropped,
 * frame wait) and agree in what the spec compares. The C may read only what the packs hold,
 * and only within the asked-for length and time (sor3_data.h); AddressSanitizer sees to that.
 *
 * Two checks of the spec itself, on one capture from each caller and up to FOLLOWED more:
 *   - After the original's end the caller runs on, once as it was and once for each register
 *     that the routine changed, with that register spoilt. If work RAM, a device access or the
 *     way differs within FOLLOW instructions, the caller reads it: it must be in --returns.
 *     It runs on through FOLLOW_WAITS - 1 frame waits.
 *   - Each register of --returns is spoilt in what the spec sees, its low byte, second byte and high
 *     word each for itself; the spec must then say no.
 * At each frame wait work RAM is compared too, and the wait has its place among the device accesses;
 * so has each DMA from work RAM, with the bytes that it takes.
 * Each replay that passed runs again with work RAM changed: see "changed work RAM" below.
 */
#define _POSIX_C_SOURCE 200809L /* alarm() */
#include <ctype.h>
#include <setjmp.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define REPLAY_NO_MAIN
#include "replay_run.c" /* its reference bus and CPU set-up; the loop here is SoR3's own */

#define SOR3_DATA_ITSELF
#include "sat_pak.h"
#include "sor3_packs.h"
#include "sor3_spec.h"

enum { TRY_CAPTURES = 24, FOLLOWED = 24, FOLLOW = 20000, FOLLOW_WAITS = 3, MAX_INSNS = 20000000, CHANGED_INSNS = 65536, WAIT_FLAG = 0xF501 };
static bool g_field_changed; /* see "changed work RAM" */
static uint32_t g_ref_insns, g_plain_insns; /* of this replay, and of the one without a change */

uint8_t g_wram[0x10000];
uint8_t sor3_edition;

static uint8_t *g_rom, *g_whole;
static size_t g_rom_size, g_whole_size;
static uint32_t g_entry, g_wait_poll;
static uint32_t g_wait_max = 8u;
static bool g_late, g_unreplayable;
static int g_leaves = -1;
static uint32_t g_dead[16][2];
static size_t g_deads;

/* --- the specs --- */
static struct {
    const char *row;
    sor3_spec_fn fn;
} g_specs[256];
static size_t g_spec_count;

void sor3_spec_register(const char *row, sor3_spec_fn fn) {
    if (g_spec_count == sizeof g_specs / sizeof g_specs[0]) abort();
    g_specs[g_spec_count].row = row;
    g_specs[g_spec_count++].fn = fn;
}

/* --- the reference --- */
static replay_result_t g_ref;
static bool g_ref_waited;
static uint32_t g_ref_waits, g_ref_dropped;
static uint32_t g_fault_at, g_ref_off; /* --faults; after which instruction there was no code */

/* Work RAM at each frame wait that both sides run through, and how low the stack had come. */
enum { WAIT_MARK = 0x01000000 }; /* the wait's place among the accesses: no 68000 address */
static struct { uint8_t *wram; uint32_t low; } *g_frames;

/* What the original did first with each byte of work RAM after its entry ([0]) and after each frame
 * wait ([1] on), and which instruction; and which wrote it last. */
enum { NOTHING, READ, WRITTEN };
typedef struct {
    uint8_t how[0x10000];
    uint32_t by[0x10000];
    uint16_t touched[0x10000]; /* the bytes with a `how`, in order */
    size_t count;
    uint8_t quiet[0x10000]; /* a copy from the plain replay: 0xFF for a byte that it did not read first */
} since_t;
static since_t *g_since;
static uint32_t g_writer[0x10000];
static uint32_t g_pc;
static bool g_blind; /* CLR and Scc read what they overwrite; nothing comes of it */

static void touch(uint32_t a, uint8_t how) {
    for (uint32_t p = g_ref_waits; g_since[p].how[a] == NOTHING; p--) {
        since_t *const t = &g_since[p];
        t->how[a] = how;
        t->by[a] = g_pc;
        t->touched[t->count++] = (uint16_t)a;
        if (p == 0u) break;
    }
}
static uint8_t wram_read(uint32_t a) {
    a &= 0xFFFFu;
    if (!g_blind) touch(a, READ);
    return g_ref.end.wram[a];
}
static void wram_write(uint32_t a, uint8_t v) {
    a &= 0xFFFFu;
    touch(a, WRITTEN);
    g_writer[a] = g_pc;
    g_ref.end.wram[a] = v;
}
static void change_wram(uint8_t *wram, uint32_t since);

/* What the replays that passed ran. */
static uint8_t g_ran[0x400000 / 2];   /* 1 in this replay, 2 in one that passed, 4 in one of g_sample */
static uint32_t g_ran_now[1u << 16];  /* the instructions of this replay, each once */
static size_t g_ran_count;
static struct { uint32_t site, to; bool passed; } g_jumps[8192];
static size_t g_jump_count;

static uint16_t rom16(uint32_t a) { return (uint16_t)(g_rom[a] << 8 | g_rom[a + 1u]); }

static bool dead(uint32_t i);

/* The VDP's control port as far as a DMA from work RAM needs it: both sides log the block that it
 * takes, for the order of the writes to it is seen nowhere else. Only if the routine itself gave the
 * length and the source. */
enum { DMA_MARK = 0x02000000 };
typedef struct {
    uint8_t reg[32];
    uint32_t given;
    bool second;
} vdp_t;
static vdp_t g_ref_vdp, g_vdp;

static bool vdp_word(vdp_t *v, uint16_t w, const uint8_t *wram, uint32_t *sum) {
    if (!v->second && (w & 0xC000u) == 0x8000u) {
        v->reg[w >> 8 & 0x1Fu] = (uint8_t)w;
        v->given |= 1u << (w >> 8 & 0x1Fu);
        return false;
    }
    v->second = !v->second;
    if (v->second || (w & 0x80u) == 0u || (v->reg[23] & 0x80u) != 0u || (v->given >> 19 & 0x1Fu) != 0x1Fu) return false;
    const uint32_t from = (uint32_t)v->reg[23] << 17 | (uint32_t)v->reg[22] << 9 | (uint32_t)v->reg[21] << 1;
    const uint32_t size = 2u * ((uint32_t)v->reg[20] << 8 | v->reg[19]);
    if (from < 0xE00000u) return false;
    *sum = 2166136261u;
    for (uint32_t i = 0u; i < (size == 0u || size > 0x10000u ? 0x10000u : size); i++) {
        const uint32_t at = (from + i) & 0xFFFFu;
        if (!dead(at)) *sum = (*sum ^ wram[at] ^ at << 8) * 16777619u;
    }
    return true;
}
/* Whether this access starts such a DMA. */
static bool vdp_sees(vdp_t *v, uint32_t addr, uint32_t value, uint8_t size, bool read, const uint8_t *wram, uint32_t *sum) {
    addr &= 0x00FFFFFFu;
    if (addr < 0xC00000u || addr >= 0xC00008u) return false;
    if (read || addr < 0xC00004u) {
        v->second = false;
        return false;
    }
    const bool first = size == 4u && vdp_word(v, (uint16_t)(value >> 16), wram, sum);
    return (size != 1u && vdp_word(v, (uint16_t)value, wram, sum)) || first;
}

/* A device or cartridge that no routine reads: a state that no game reaches. */
static uint32_t dev_read(void *ctx, uint32_t addr, uint8_t size) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xE00000u) { /* only while reference() watches: else the CPU has it itself */
        uint32_t v = 0u;
        for (unsigned i = 0u; i < size; i++) v = v << 8 | wram_read(addr + i);
        return v;
    }
    if (!((addr >= 0xA00000u && addr < 0xA12000u) || (addr >= 0xC00000u && addr < 0xC00020u))) {
        ((replay_bus_t *)ctx)->bad = true;
        return 0u;
    }
    uint32_t sum;
    (void)vdp_sees(&g_ref_vdp, addr, 0u, size, true, NULL, &sum);
    return replay_read(ctx, addr, size);
}
static uint8_t dev_read8(void *ctx, uint32_t a) { return (uint8_t)dev_read(ctx, a, 1u); }
static uint16_t dev_read16(void *ctx, uint32_t a) { return (uint16_t)dev_read(ctx, a, 2u); }
static uint32_t dev_read32(void *ctx, uint32_t a) { return dev_read(ctx, a, 4u); }

static void dev_write(void *ctx, uint32_t addr, uint32_t v, uint8_t size) {
    if ((addr & 0x00FFFFFFu) < 0xE00000u) {
        replay_result_t *const out = ((replay_bus_t *)ctx)->out;
        uint32_t sum;
        replay_log(ctx, addr, v, size);
        if (vdp_sees(&g_ref_vdp, addr, v, size, false, out->end.wram, &sum) && out->write_count < REPLAY_MAX_WRITES) {
            out->writes[out->write_count++] = (replay_write_t){DMA_MARK, sum, 0u, 0u};
        }
    } else {
        for (unsigned i = 0u; i < size; i++) wram_write(addr + i, (uint8_t)(v >> 8u * (size - 1u - i)));
    }
}
static void dev_write8(void *ctx, uint32_t a, uint8_t v) { dev_write(ctx, a, v, 1u); }
static void dev_write16(void *ctx, uint32_t a, uint16_t v) { dev_write(ctx, a, v, 2u); }
static void dev_write32(void *ctx, uint32_t a, uint32_t v) { dev_write(ctx, a, v, 4u); }

static void begin(m68k_t *cpu, replay_bus_t *bus, const replay_state_t *in, replay_result_t *out) {
    replay_begin(cpu, bus, g_rom, (uint32_t)g_rom_size, in, out);
    g_ref_vdp = (vdp_t){0};
    cpu->bus.read8 = dev_read8;
    cpu->bus.read16 = dev_read16;
    cpu->bus.read32 = dev_read32;
    cpu->bus.write8 = dev_write8;
    cpu->bus.write16 = dev_write16;
    cpu->bus.write32 = dev_write32;
}

static void note(uint32_t pc) {
    if (g_ran[pc >> 1] & 1u || g_ran_count == sizeof g_ran_now / sizeof g_ran_now[0]) return;
    g_ran[pc >> 1] |= 1u;
    g_ran_now[g_ran_count++] = pc;
}

static bool chooses(uint16_t op) { /* Bcc, DBcc, or JMP or JSR through a register or an index */
    const unsigned mode = op >> 3 & 7u;
    if ((op & 0xF000u) == 0x6000u) return (op & 0x0F00u) > 0x0100u; /* not BRA or BSR */
    if ((op & 0xF0F8u) == 0x50C8u) return true;
    return ((op & 0xFFC0u) == 0x4EC0u || (op & 0xFFC0u) == 0x4E80u) &&
           (mode == 2u || mode == 5u || mode == 6u || (mode == 7u && (op & 7u) == 3u));
}

/* The sound driver is not lifted here: both sides note the call and its request, and get the
 * same answer, refused one time in four. Nothing else of it happens. */
enum { SOUND_TICK = 0x1A8000, SOUND_REQUEST = 0x1A8004, SOUND_START = 0x1A8008 };
static uint32_t sound_answer(uint32_t calls) {
    return ((replay_read_seed + calls) * 0x9E3779B1u) >> 30 == 3u ? 0xFFFFFFFFu : 0u;
}
static uint32_t g_ref_sounds, g_sounds;

static void reference(const replay_state_t *in) {
    static m68k_t cpu;
    replay_bus_t bus;
    begin(&cpu, &bus, in, &g_ref);
    cpu.bus.fast_wram = NULL; /* so that every access is seen */
    for (uint32_t p = 0u; p <= g_wait_max; p++) {
        for (size_t i = 0u; i < g_since[p].count; i++) {
            g_since[p].how[g_since[p].touched[i]] = NOTHING;
            g_writer[g_since[p].touched[i]] = 0u;
        }
        g_since[p].count = 0u;
    }
    g_ref_waited = false;
    g_ref_off = 0u;
    uint32_t last = 0u;
    g_ref_waits = g_ref_dropped = g_ref_sounds = 0u;
    while (g_ran_count != 0u) g_ran[g_ran_now[--g_ran_count] >> 1] &= 6u;
    for (size_t i = 0; i < g_jump_count; i++) {
        if (!g_jumps[i].passed) g_jumps[i--] = g_jumps[--g_jump_count];
    }
    g_ref.stack_low = in->a[7];
    if (!replay_in_wram(in->a[7])) return;
    const uint32_t up = in->a[7] + replay_frame;
    /* With a changed field the original can go round for ever. */
    const uint32_t most = g_field_changed ? g_plain_insns + CHANGED_INSNS : MAX_INSNS;
    for (g_ref_insns = 0u; g_ref_insns < most; g_ref_insns++) {
        const uint32_t pc = cpu.pc & 0x00FFFFFFu;
        if (pc == g_wait_poll) {
            if (g_ref_waits == g_wait_max) {
                g_ref.supported = g_ref_waited = true;
                break;
            }
            if (g_ref.end.wram[WAIT_FLAG] != 0u) { /* VBlank came and did no more than end the wait */
                if (g_ref.write_count == REPLAY_MAX_WRITES) break;
                g_ref.writes[g_ref.write_count++] = (replay_write_t){WAIT_MARK, 0u, 0u, 0u};
                memcpy(g_frames[g_ref_waits].wram, g_ref.end.wram, sizeof g_ref.end.wram);
                g_frames[g_ref_waits++].low = g_ref.stack_low;
                g_ref.end.wram[WAIT_FLAG] = 0u;
                change_wram(g_ref.end.wram, g_ref_waits);
            }
        }
        const bool sound = pc == SOUND_TICK || pc == SOUND_REQUEST || pc == SOUND_START;
        if (!sound && pc + 1u >= g_rom_size) {
            g_ref_off = last;
            break;
        }
        last = pc;
        uint16_t op;
        if (sound) {
            const bool request = pc == SOUND_REQUEST;
            if (g_ref.write_count == REPLAY_MAX_WRITES || !replay_in_wram(cpu.a[7])) break;
            g_ref.writes[g_ref.write_count++] = (replay_write_t){pc, request ? cpu.d[0] : 0u, 4u, 0u};
            if (request) cpu.d[0] = sound_answer(g_ref_sounds++);
            cpu.pc = sor3_be32(&g_ref.end.wram[cpu.a[7] & 0xFFFFu]);
            cpu.a[7] += 4u;
            op = 0x4E75u;
        } else {
            note(pc);
            op = rom16(pc);
            g_pc = pc;
            g_blind = ((op & 0xFF00u) == 0x4200u || (op & 0xF0C0u) == 0x50C0u) && (op & 0x38u) != 8u;
            (void)m68k_step(&cpu);
        }
        const uint32_t to = cpu.pc & 0x00FFFFFFu;
        if (chooses(op)) {
            size_t k = 0u;
            while (k < g_jump_count && (g_jumps[k].site != pc || g_jumps[k].to != to)) k++;
            if (k == g_jump_count && k < sizeof g_jumps / sizeof g_jumps[0]) {
                g_jumps[g_jump_count].site = pc;
                g_jumps[g_jump_count].to = to;
                g_jumps[g_jump_count++].passed = false;
            }
        }
        if (cpu.faulted || bus.bad) break;
        if ((op == 0x4E75u || op == 0x4E73u) && cpu.a[7] - in->a[7] - 1u < 0x100u) {
            /* An RTS that takes a return address from above the entry's stack: the routine's own
             * (the first), or its caller's after ADDQ #4,A7. */
            g_ref_dropped = (cpu.a[7] - up) / 4u;
            g_ref.supported = cpu.a[7] >= up;
            break;
        }
        if (g_leaves >= 0 && op == (0x4ED0u | (unsigned)g_leaves) && cpu.a[7] == in->a[7] &&
            to == (in->a[g_leaves] & 0x00FFFFFFu)) {
            g_ref.supported = true;
            break;
        }
        if (cpu.a[7] < g_ref.stack_low && cpu.a[7] != 0u) g_ref.stack_low = cpu.a[7];
    }
    replay_end(&cpu, &g_ref);
    /* A write to the cartridge does nothing: through an object's address that is 0, say. */
    uint32_t kept = 0u;
    for (uint32_t i = 0u; i < g_ref.write_count; i++) {
        const uint32_t at = g_ref.writes[i].addr;
        if (at >= 0x400000u || at == SOUND_TICK || at == SOUND_REQUEST || at == SOUND_START) g_ref.writes[kept++] = g_ref.writes[i];
    }
    g_ref.write_count = kept;
}

/* --- the candidate's platform --- */
enum { RETURNED, WAITED, HALTED };
static int g_stopped; /* sor3_stop_t, or -1 */
static jmp_buf g_out;
static char g_why[160];
static uint32_t g_waits;
static bool g_asked_dropped;
static replay_write_t g_dev[REPLAY_MAX_WRITES];
static uint32_t g_dev_count, g_dev_reads;

static _Noreturn void halt(const char *format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(g_why, sizeof g_why, format, args);
    va_end(args);
    longjmp(g_out, HALTED);
}

_Noreturn void sor3_stop(sor3_stop_t why, uint32_t address, uint32_t value) {
    static const char *const k_what[] = {"no byte in the packs", "no such stream", "no case for the jump",
                                         "a routine not lifted yet", "the original's own fault"};
    g_stopped = why;
    halt("stop: %s, $%06X, %X", k_what[why], (unsigned)address, (unsigned)value);
}
void sor3_bad_address(uint32_t addr) {
    halt("work RAM asked for at $%06X, which is odd or not work RAM", (unsigned)(addr & 0xFFFFFFu));
}

/* The routine that is being compared wrote these bytes (sor3_w8 and sor3_w16, not memcpy). */
static uint8_t g_noted[0x10000];
void sor3_note_write(uint32_t addr, uint32_t size) {
    for (; size != 0u; size--) g_noted[(addr + size - 1u) & 0xFFFFu] = 1u;
}

static bool dead(uint32_t i) {
    for (size_t k = 0; k < g_deads; k++) {
        if (i >= g_dead[k][0] && i <= g_dead[k][1]) return true;
    }
    return false;
}

/* How many bytes of work RAM differ from the original's outside its stack, [low, high). */
static uint32_t differing(const uint8_t *ref, uint32_t low, uint32_t high, uint32_t *first) {
    uint32_t differ = 0u;
    for (uint32_t i = 0u; i < 0x10000u; i++) {
        if (g_wram[i] == ref[i] || (i >= low && i < high) || dead(i)) continue;
        if (differ++ == 0u) *first = i;
    }
    return differ;
}

static void dev_log(uint32_t addr, uint32_t value, uint8_t size, uint8_t read);
static void forget_copies(void);
static uint32_t g_stack; /* the entry's A7 */
static bool g_wait_differs; /* the C was halted for what the harness found, not for a stop of its own */

void sor_yield_frame(void) {
    if (g_waits == g_wait_max) longjmp(g_out, WAITED);
    forget_copies(); /* what runs in between may read all it likes */
    if (g_waits < g_ref_waits) {
        const uint8_t *const ref = g_frames[g_waits].wram;
        uint32_t first = 0u;
        const uint32_t differ = differing(ref, g_frames[g_waits].low & 0xFFFFu, g_stack & 0xFFFFu, &first);
        if (differ != 0u) {
            g_wait_differs = true;
            halt("%u bytes of work RAM differ at frame wait %u, first $FF%04X: %02X, the original %02X", (unsigned)differ,
                 (unsigned)g_waits + 1u, (unsigned)first, g_wram[first], ref[first]);
        }
    }
    dev_log(WAIT_MARK, 0u, 0u, 0u);
    g_wram[WAIT_FLAG] = 0u;
    g_waits++;
    change_wram(g_wram, g_waits);
}

unsigned sor3_spec_dropped(void) {
    g_asked_dropped = true;
    return g_ref_dropped;
}

uint32_t sor3_spec_stream_before(uint32_t at) {
    const uint8_t *const index = g_whole + 0x300000u;
    uint32_t found = 0u;
    for (uint32_t i = 0u; i < 4096u / 6u; i++) {
        const uint32_t start = (uint32_t)index[6u * i] << 16 | sor3_be16(index + 6u * i + 1u);
        if (start + 5u <= at) found = start;
    }
    return found;
}

static void dev_log(uint32_t addr, uint32_t value, uint8_t size, uint8_t read) {
    if (g_dev_count == REPLAY_MAX_WRITES) halt("too many device accesses");
    g_dev[g_dev_count++] = (replay_write_t){addr == WAIT_MARK || addr == DMA_MARK ? addr : addr & 0x00FFFFFFu, value, size, read};
    uint32_t sum;
    if (size != 0u && vdp_sees(&g_vdp, addr, value, size, read != 0u, g_wram, &sum)) dev_log(DMA_MARK, sum, 0u, 0u);
}
void sor3_dev_write(uint32_t addr, uint32_t value, uint8_t size) { dev_log(addr, value, size, 0u); }
uint32_t sor3_dev_read(uint32_t addr, uint8_t size) {
    const uint32_t value = replay_device_value(addr, size, g_dev_reads++);
    dev_log(addr, value, size, 1u);
    return value;
}
void sor3_sound_start(void) { dev_log(SOUND_START, 0u, 4u, 0u); }
void sor3_sound_tick(void) { dev_log(SOUND_TICK, 0u, 4u, 0u); }
uint32_t sor3_sound_request(uint32_t request) {
    dev_log(SOUND_REQUEST, request, 4u, 0u);
    return sound_answer(g_sounds++);
}
void sor3_dev_tiles(const uint8_t *from, uint32_t size) {
    if (size % 4u != 0u) halt("%u bytes of tiles", (unsigned)size);
    for (; size != 0u; size -= 4u, from += 4) dev_log(SOR3_VDP_DATA, sor3_be32(from), 4u, 0u);
}
void sor3_dev_cells(const uint8_t *from, uint32_t n) {
    for (; n != 0u; n--, from += 2) dev_log(SOR3_VDP_DATA, sor3_be16(from), 2u, 0u);
}

/* Late reads. The packs should have had what a recorded game asks for; a chosen value can ask
 * for what only the whole file has. */
static bool g_trying;
static unsigned long g_try_late;
void sor3_late_read(uint32_t sector, uint8_t *to) {
    const uint32_t at = sector * 2048u;
    if (g_trying) g_try_late++;
    else if (!g_late) halt("no pack has the byte or stream at $%06X", (unsigned)sor3_late_last[(sor3_late_count - 1u) % 4u]);
    memset(to, 0xEE, SOR3_LATE_SLOT_BYTES);
    if (at >= g_whole_size) halt("a late read past the file");
    const size_t left = g_whole_size - at;
    memcpy(to, g_whole + at, left < SOR3_LATE_SLOT_BYTES ? left : SOR3_LATE_SLOT_BYTES);
}

/* Each lookup's bytes in memory of their own, taken back at the fourth later lookup, as the
 * slots of the late reads would be. An odd address stays odd. */
static uint8_t *g_copies[4];
static uint32_t g_copy, g_last_stream;

static void forget_copies(void) {
    for (unsigned i = 0; i < 4u; i++) {
        free(g_copies[i]);
        g_copies[i] = NULL;
    }
    g_last_stream = 0u;
}
static const uint8_t *copy(uint32_t addr, const uint8_t *from, uint32_t len) {
    if (len > 2048u) halt("a lookup of %u bytes at $%06X; 2,048 is the most", (unsigned)len, (unsigned)addr);
    if (g_late) return from;
    const uint32_t odd = addr & 1u;
    uint8_t *const p = malloc(len + odd);
    if (p == NULL) abort();
    if (len != 0u) memcpy(p + odd, from, len);
    free(g_copies[g_copy % 4u]);
    g_copies[g_copy++ % 4u] = p;
    return p + odd;
}
const uint8_t *sor3_checked_data(uint32_t addr, uint32_t len) {
    const uint8_t *const p = sor3_data(addr, len);
    return (addr & 0x00FFFFFFu) >= 0xFF0000u ? p : copy(addr, p, len);
}
static void find_stream_asks(uint32_t addr) { /* the index and the stream's head are asks too */
    if (addr == g_last_stream) return;
    (void)copy(0u, g_wram, 0u);
    (void)copy(0u, g_wram, 0u);
    g_last_stream = addr;
}
uint32_t sor3_checked_stream_size(uint32_t addr) {
    const uint32_t size = sor3_stream_size(addr);
    find_stream_asks(addr);
    return size;
}
const uint8_t *sor3_checked_stream(uint32_t addr, uint32_t offset, uint32_t len) {
    const uint8_t *const p = sor3_stream(addr, offset, len);
    find_stream_asks(addr);
    return copy(offset, p, len);
}
const uint8_t *sor3_checked_stream_table(uint32_t addr) {
    const uint8_t *const p = sor3_stream_table(addr);
    return copy(addr, p, (uint32_t)((const uint8_t *)memchr(p, 0xFF, 160u) - p) + 1u);
}

/* --- registers by name: D0.b D0.w D0 A1 X N Z V C --- */
enum { FLAGS = 15 }; /* 0-7 D0-D7, 8-14 A0-A6, 15 the condition codes */
typedef struct {
    unsigned reg;
    uint32_t mask;
} reg_t;

static uint32_t *reg_at(replay_state_t *s, unsigned reg) { return reg < 8u ? &s->d[reg] : &s->a[reg - 8u]; }

static uint32_t reg_get(const replay_state_t *s, unsigned reg) {
    return reg == FLAGS ? s->sr & 0x1Fu : reg < 8u ? s->d[reg] : s->a[reg - 8u];
}
static void reg_set(replay_state_t *s, unsigned reg, uint32_t v) {
    if (reg == FLAGS) s->sr = (uint16_t)((s->sr & ~0x1Fu) | (v & 0x1Fu));
    else *reg_at(s, reg) = v;
}

static reg_t reg_parse(const char *s, size_t n) {
    static const char k_flags[] = "CVZNX";
    if (n == 1u && strchr(k_flags, s[0]) != NULL) return (reg_t){FLAGS, 1u << (strchr(k_flags, s[0]) - k_flags)};
    if ((n == 2u || n == 4u) && (s[0] == 'D' || s[0] == 'A') && s[1] >= '0' && s[1] <= '7' && (n == 2u || s[2] == '.')) {
        const uint32_t mask = n == 2u || s[3] == 'l' ? 0xFFFFFFFFu : s[3] == 'w' ? 0xFFFFu : s[3] == 'b' ? 0xFFu : 0u;
        if (mask != 0u) return (reg_t){(s[0] == 'A' ? 8u : 0u) + (unsigned)(s[1] - '0'), mask};
    }
    fprintf(stderr, "not a register: %.*s\n", (int)n, s);
    exit(2);
}
static const char *reg_name(unsigned reg, uint32_t mask) {
    static char name[8];
    if (reg == FLAGS) snprintf(name, sizeof name, "%c", mask == 1u ? 'C' : mask == 2u ? 'V' : mask == 4u ? 'Z' : mask == 8u ? 'N' : 'X');
    else snprintf(name, sizeof name, "%c%u%s", reg < 8u ? 'D' : 'A', reg & 7u, mask == 0xFFu ? ".b" : mask == 0xFF00u ? ".w" : "");
    return name;
}
static size_t reg_list(const char *s, reg_t *out, size_t most) {
    size_t count = 0u;
    while (*s != '\0') {
        const size_t n = strcspn(s, ",");
        if (count == most) {
            fprintf(stderr, "more than %zu registers: %s\n", most, s);
            exit(2);
        }
        out[count++] = reg_parse(s, n);
        s += n + (s[n] == ',');
    }
    return count;
}
static reg_t g_returns[32], g_unread[32];
static size_t g_return_count, g_unread_count;
static const uint32_t k_part[3] = {0xFFu, 0xFF00u, 0xFFFF0000u};
static bool g_return_seen[32][3]; /* the spec said no when that part was spoilt */
static bool g_live[16][3];     /* reported */

/* --- what callers read --- */

/* The state after FOLLOW instructions from `from`, or at the FOLLOW_WAITS-th frame wait. The stack that it
 * used is [low, high). */
static void follow(const replay_state_t *from, replay_result_t *out, uint32_t *low, uint32_t *high) {
    static m68k_t cpu;
    replay_bus_t bus;
    begin(&cpu, &bus, from, out);
    *low = *high = from->a[7] & 0xFFFFu;
    unsigned waits = 0u;
    for (uint32_t n = 0u; n < FOLLOW; n++) {
        const uint32_t pc = cpu.pc & 0x00FFFFFFu;
        if (pc + 1u >= g_rom_size) break;
        if (pc == g_wait_poll && out->end.wram[WAIT_FLAG] != 0u) { /* a caller can hold a result over it */
            if (++waits == FOLLOW_WAITS) break;
            out->end.wram[WAIT_FLAG] = 0u;
        }
        (void)m68k_step(&cpu);
        if (cpu.faulted || bus.bad) break;
        const uint32_t a7 = cpu.a[7] & 0xFFFFu;
        if (a7 != 0u && a7 < *low) *low = a7;
        if (a7 == 0u || a7 > *high) *high = a7 == 0u ? 0x10000u : a7;
    }
    replay_end(&cpu, out);
}

static bool same_accesses(const replay_write_t *x, uint32_t nx, const replay_write_t *y, uint32_t ny) {
    if (nx != ny) return false;
    for (uint32_t i = 0; i < nx; i++) {
        if (x[i].addr != y[i].addr || x[i].value != y[i].value || x[i].size != y[i].size || x[i].read != y[i].read) return false;
    }
    return true;
}

static unsigned long g_missing_returns;

static bool named(const reg_t *list, size_t n, unsigned reg, uint32_t mask) {
    for (size_t i = 0; i < n; i++) {
        if (list[i].reg == reg && (list[i].mask & mask) == mask) return true;
    }
    return false;
}

static void find_live(const replay_state_t *in) {
    static replay_result_t plain, spoilt;
    static replay_state_t from;
    uint32_t low, high;
    bool have = false;
    for (unsigned reg = 0u; reg <= FLAGS; reg++) {
        const uint32_t was = reg_get(in, reg), is = reg_get(&g_ref.end, reg);
        for (unsigned bit = 0u; bit < (reg == FLAGS ? 5u : 3u); bit++) {
            const uint32_t mask = reg == FLAGS ? 1u << bit : k_part[bit];
            if (((was ^ is) & mask) == 0u || named(g_returns, g_return_count, reg, mask) ||
                named(g_unread, g_unread_count, reg, mask) || (reg != FLAGS && g_live[reg][bit])) continue;
            if (!have) follow(&g_ref.end, &plain, &low, &high);
            have = true;
            /* Another value, and what tells zero from the rest. */
            for (unsigned k = 0u; k < 2u; k++) {
                from = g_ref.end;
                const uint32_t other = reg == FLAGS || k == 0u ? is ^ (0x5A5A5A5Au & mask) ^ (reg == FLAGS ? mask ^ (0x5A5A5A5Au & mask) : 0u)
                                       : (is & mask) == 0u     ? is | (0x01010101u & mask)
                                                               : is & ~mask;
                reg_set(&from, reg, other);
                uint32_t low2, high2;
                follow(&from, &spoilt, &low2, &high2);
                if (low2 < low) low = low2;
                if (high2 > high) high = high2;
                bool differs = plain.end.pc != spoilt.end.pc ||
                               !same_accesses(plain.writes, plain.write_count, spoilt.writes, spoilt.write_count);
                differs = differs || memcmp(plain.end.wram, spoilt.end.wram, low) != 0 ||
                          memcmp(plain.end.wram + high, spoilt.end.wram + high, 0x10000u - high) != 0;
                if (!differs) continue;
                printf("  callers read %s after the return (frame %u, to $%06X); name it in @returns and compare it\n",
                       reg_name(reg, mask), (unsigned)in->frame, (unsigned)g_ref.end.pc);
                g_missing_returns++;
                if (reg != FLAGS) g_live[reg][bit] = true;
                break;
            }
        }
    }
}

/* --- one replay --- */
enum { C_SECONDS = 10 };
static sor3_spec_fn g_spec;
static unsigned long g_faults, g_total, g_passed, g_left_out, g_shown;

static int candidate(const replay_state_t *in, const replay_result_t *ref, bool *says) {
    static volatile int how;
    memcpy(g_wram, in->wram, sizeof g_wram);
    g_stack = in->a[7];
    g_waits = g_dev_count = g_dev_reads = g_sounds = 0u;
    g_asked_dropped = g_wait_differs = false;
    g_vdp = (vdp_t){0};
    memset(g_noted, 0, sizeof g_noted);
    g_stopped = -1;
    sor3_late_count = 0u;
    *says = false;
    sor3_data_forget();
    how = setjmp(g_out);
    alarm(C_SECONDS); /* a loop without an end stops the run */
    if (how == RETURNED) *says = g_spec(in, ref);
    alarm(0u);
    forget_copies();
    return how;
}

static bool passed(void) {
    g_passed++;
    for (size_t i = 0; i < g_ran_count; i++) g_ran[g_ran_now[i] >> 1] |= 2u;
    for (size_t i = 0; i < g_jump_count; i++) g_jumps[i].passed = true;
    return true;
}

/* Whether the C did what the original did. False also for a state that the original cannot run, and
 * for one with a changed field at which the C stops: the game need not have it. What was wrong before
 * the stop counts all the same. */
static bool check(const replay_state_t *in, unsigned long number, const char *what, bool plain) {
    g_total++;
    replay_read_seed = (uint32_t)number;
    reference(in);
    if (!g_ref.supported && g_fault_at != 0u && g_ref_off == g_fault_at) {
        bool said;
        if (candidate(in, &g_ref, &said) != HALTED || g_stopped != SOR3_STOP_FAULT) {
            if (g_shown++ < 5u) printf("  %s %lu frame %u: the original runs off, and the C does not stop\n", what, number, (unsigned)in->frame);
            return false;
        }
        g_faults++;
        return passed();
    }
    if (!g_ref.supported) {
        g_left_out++;
        if (plain && !g_unreplayable && g_shown++ < 5u) {
            printf("  %s %lu frame %u: the original did not end (at $%06X)\n", what, number, (unsigned)in->frame,
                   (unsigned)g_ref.end.pc);
        }
        return false;
    }
    bool says;
    const int how = candidate(in, &g_ref, &says);
    uint32_t same = 0u;
    while (same < g_dev_count && same < g_ref.write_count && same_accesses(&g_dev[same], 1u, &g_ref.writes[same], 1u)) same++;
    /* A C that was halted has made too few accesses, but none of its own. */
    const bool accesses_differ = same != g_dev_count || (how != HALTED && same != g_ref.write_count);
    if (how == HALTED && g_field_changed && !g_wait_differs && !accesses_differ) {
        g_left_out++;
        return false;
    }
    const uint32_t low = g_ref.stack_low & 0xFFFFu, high = in->a[7] & 0xFFFFu;
    uint32_t first = 0u;
    const uint32_t differ = differing(g_ref.end.wram, low, high, &first);
    char why[320] = "";
    size_t n = 0u;
#define WHY(...) n += (size_t)snprintf(why + n, sizeof why - n, __VA_ARGS__)
    if (how == HALTED) WHY("%s; ", g_why);
    else if ((how == WAITED) != g_ref_waited || g_waits != g_ref_waits) {
        WHY("%u frame waits, the original %u; ", (unsigned)g_waits, (unsigned)g_ref_waits);
    } else if (how == RETURNED && !says) WHY("the spec says no (what callers read); ");
    else if (how == RETURNED && g_ref_dropped != 0u && !g_asked_dropped) {
        WHY("the original dropped %u return address, and the spec does not ask; ", (unsigned)g_ref_dropped);
    }
    if (how != HALTED && differ != 0u) {
        WHY("%u bytes of work RAM differ, first $FF%04X: %02X, the original %02X; ", (unsigned)differ, (unsigned)first,
            g_wram[first], g_ref.end.wram[first]);
    }
    if (accesses_differ) {
        WHY("device access %u of %u, the original's %u, differs%s; ", (unsigned)same, (unsigned)g_dev_count, (unsigned)g_ref.write_count,
            same < g_dev_count && same < g_ref.write_count && g_dev[same].addr == DMA_MARK && g_ref.writes[same].addr == DMA_MARK
                ? " (the work RAM that a DMA takes)" : "");
    }
    if (n != 0u) {
        if (g_shown++ < 5u) printf("  %s %lu frame %u: %s\n", what, number, (unsigned)in->frame, why);
        return false;
    }
    return passed();
}

/* A return value that is wrong in its low byte, its second byte or its high word must make the spec
 * say no: each part for itself. */
static uint32_t return_part(size_t i, unsigned k) {
    if (g_returns[i].reg == FLAGS) return k == 0u ? g_returns[i].mask : 0u;
    return g_returns[i].mask & k_part[k];
}
static void spoil_returns(const replay_state_t *in) {
    static replay_result_t wrong;
    for (size_t i = 0; i < g_return_count; i++) {
        for (unsigned k = 0u; k < 3u; k++) {
            const uint32_t part = return_part(i, k);
            if (part == 0u || g_return_seen[i][k]) continue;
            wrong = g_ref;
            reg_set(&wrong.end, g_returns[i].reg, reg_get(&g_ref.end, g_returns[i].reg) ^ (g_returns[i].reg == FLAGS ? part : 0x81018101u & part));
            bool says;
            if (candidate(in, &wrong, &says) == RETURNED && !says) g_return_seen[i][k] = true;
        }
    }
}

/* --- changed work RAM ---
 * What a replay cannot show as it was recorded, because a byte had the value already or nothing came
 * in between. Each replay that passed runs again
 *   - with every byte changed that the original did not read first, at the entry and at each frame
 *     wait: a write missing in the C, or one too many, shows;
 *   - with every byte changed that the original had read and wrote with the value it had before;
 *   - with every byte changed that the C wrote and the original only read;
 *   - with the bytes changed that one instruction reads first, or writes back as they were, each in
 *     four ways (k_ways): a field that the C does not read, or reads with another sign or width, or
 *     holds in a local variable over a wait, or a test for 0 that it left out. An instruction is
 *     through with a way after CHANGES / PASSED replays that passed, or CHANGES that did not count;
 *   - the same four ways for each value that a --try sets, whatever the captures did before: for each
 *     combination of values, by each instruction that reads it, in TRIED states that pass. Otherwise
 *     a word read as a byte passes, if the instruction was through before a kind was tried for which
 *     the other byte matters.
 * In all but the first the original can go another way. That is a replay like any other, but one at
 * which the original cannot run or the C stops (an odd address, no case for a jump) does not count. */
enum { CHANGES = 32, PASSED = 8, MAX_FIELDS = 4096 };
enum { TRIED = 1 };
enum { FIELD, FIELD_AFTER_WAIT, WRITTEN_BACK, KINDS };
/* `was`: the bits that were set, so that all of it becomes 0. */
static const struct { uint8_t first, last, all, was; } k_ways[] = {{0u, 0u, 0xFFu, 0u}, {0x80u, 0u, 0u, 0u}, {0u, 0x01u, 0u, 0u}, {0u, 0u, 0u, 0xFFu}};
enum { WAYS = sizeof k_ways / sizeof k_ways[0] };
static uint8_t g_done[KINDS][WAYS][0x400000 / 2];
static uint8_t g_counted[0x400000 / 2]; /* by instruction: 1 a changed replay did not count, 2 one did */
static bool g_reads_dead[0x400000 / 2]; /* by instruction: it reads what --dead keeps from a change */
static bool g_fixed[0x400000 / 2], g_kept[0x400000 / 2]; /* --fixed, and where it kept a byte from a change */

static bool is_fixed(uint32_t pc) { return g_fixed[pc >> 1] && (g_kept[pc >> 1] = true); }

typedef struct { uint16_t at, next; uint8_t was; } byte_t; /* `next` 0: the last one */
static byte_t g_bytes[0x10000];
typedef struct {
    uint32_t pc, since, kind, place; /* `place`: which part of a chosen value */
    uint16_t first, last;
} field_t;
static field_t g_fields[MAX_FIELDS];
static size_t g_field_count;
static uint16_t g_field_of[0x400000 / 2];

static uint32_t g_quiet_waits; /* the frame waits of the plain replay */
static enum { AS_IT_WAS, QUIET, LIST } g_change;
static uint32_t g_list_since;
static uint8_t g_list[0x10000]; /* the change of each byte */

static void change_wram(uint8_t *wram, uint32_t since) {
    const uint8_t *const by = g_change == QUIET && since <= g_quiet_waits ? g_since[since].quiet
                            : g_change == LIST && since == g_list_since   ? g_list : NULL;
    if (by != NULL) for (uint32_t i = 0u; i < 0x10000u; i++) wram[i] ^= by[i];
}

/* One more replay with the change that is set. 1: it passed, 0: it did not count, -1: it failed. */
static int changed(const replay_state_t *in, unsigned long number, const char *what) {
    static replay_state_t s;
    const unsigned long out = g_left_out, late = g_try_late;
    s = *in;
    change_wram(s.wram, 0u);
    const bool good = check(&s, number, what, false);
    g_change = AS_IT_WAS;
    g_try_late = late;
    if (g_left_out == out) return good ? 1 : -1;
    g_left_out--;
    g_total--;
    return 0;
}

static void too_many(const char *what) {
    fprintf(stderr, "too many %s: the run would leave a check out\n", what);
    exit(2);
}

/* The work RAM that the --try of this replay set to chosen values, and which combination of them. */
enum { MOST_SETS = 32, TRIED_SLOTS = 1 << 22 };
static struct { uint32_t at, size; } g_sets[MOST_SETS];
static size_t g_set_count;
static uint64_t g_combination;

/* In how many states a way was through for a value: for this combination, its set-th value, the part of
 * it, the instruction and the wait before it. An open hash, for most combinations meet few instructions. */
static uint8_t *tried_done(size_t set, const field_t *f, unsigned way) {
    static struct { uint64_t key; uint32_t since; uint8_t done; } slots[TRIED_SLOTS];
    static size_t used;
    const uint64_t key = g_combination << 32 | (uint64_t)set << 27 | (uint64_t)f->place << 24 | (uint64_t)(f->pc >> 1) << 3 | way << 1 | 1u;
    size_t i = (size_t)((key + ((uint64_t)f->since << 40)) * 0x9E3779B97F4A7C15ull >> 42);
    while (slots[i].key != 0u && (slots[i].key != key || slots[i].since != f->since)) i = (i + 1u) % TRIED_SLOTS;
    if (slots[i].key == 0u && ++used > TRIED_SLOTS / 2) too_many("values to try");
    slots[i].key = key;
    slots[i].since = f->since;
    return &slots[i].done;
}

static void add_field(uint32_t since, uint32_t kind, uint32_t pc, uint16_t at, uint8_t was, size_t *bytes) {
    bool open = false;
    if (is_fixed(pc)) return;
    for (unsigned w = 0u; w < WAYS; w++) open = open || g_done[kind][w][pc >> 1] < CHANGES;
    if (!open) return;
    if (*bytes + 1u == sizeof g_bytes / sizeof g_bytes[0]) too_many("bytes to change");
    uint16_t *const of = &g_field_of[pc >> 1];
    const uint16_t here = (uint16_t)++*bytes;
    g_bytes[here] = (byte_t){at, 0u, was};
    if (*of == 0u) {
        if (g_field_count == MAX_FIELDS) too_many("instructions that read work RAM");
        g_fields[g_field_count++] = (field_t){pc, since, kind, 0u, here, here};
        *of = (uint16_t)g_field_count;
    } else {
        field_t *const f = &g_fields[*of - 1u];
        g_bytes[f->last].next = here;
        f->last = here;
    }
}

#define STACK(at) ((((at) - low) & 0xFFFFu) < size)
/* The chosen values that the original reads first, at the entry or, if they are still there, after a wait:
 * each value whole, and each word and byte of it by itself, however the original reads them. */
static void add_tried(const replay_state_t *in, uint32_t since, size_t *bytes) {
    const since_t *const t = &g_since[since];
    const uint8_t *const was = since == 0u ? in->wram : g_frames[since - 1u].wram;
    const uint32_t low = g_ref.stack_low & 0xFFFFu, size = in->a[7] + replay_frame - g_ref.stack_low;
    for (size_t k = 0u; k < g_set_count; k++) {
        uint32_t place = 0u;
        for (uint32_t part = g_sets[k].size; part != 0u; part /= 2u) {
            for (uint32_t from = 0u; from < g_sets[k].size; from += part, place++) {
                field_t f = {0u, since, KINDS + (uint32_t)k, place, 0u, 0u};
                for (uint32_t i = from; i < from + part; i++) {
                    const uint16_t at = (uint16_t)(g_sets[k].at + i);
                    if (t->how[at] != READ || STACK(at) || dead(at) || is_fixed(t->by[at]) || was[at] != in->wram[at]) continue;
                    if (*bytes + 1u == sizeof g_bytes / sizeof g_bytes[0]) too_many("bytes to change");
                    g_bytes[++*bytes] = (byte_t){at, 0u, was[at]};
                    if (f.first == 0u) f.first = (uint16_t)*bytes, f.pc = t->by[at];
                    else g_bytes[f.last].next = (uint16_t)*bytes;
                    f.last = (uint16_t)*bytes;
                }
                if (f.first == 0u) continue;
                if (g_field_count == MAX_FIELDS) too_many("instructions that read work RAM");
                g_fields[g_field_count++] = f;
            }
        }
    }
}

static void show_numbers(const replay_state_t *in);

static void again(const replay_state_t *in, unsigned long number) {
    static uint8_t back[0x10000], only[0x10000];
    if (!g_ref.supported || g_late) return;
    const uint32_t low = g_ref.stack_low & 0xFFFFu, size = in->a[7] + replay_frame - g_ref.stack_low;
    size_t bytes = 0u;
    bool has_back = false, has_only = false;
    g_field_count = 0u;
    g_quiet_waits = g_ref_waits;
    g_plain_insns = g_ref_insns;
    memset(back, 0, sizeof back);
    for (uint32_t p = 0u; p <= g_ref_waits; p++) {
        since_t *const t = &g_since[p];
        const uint8_t *const was = p == 0u ? in->wram : g_frames[p - 1u].wram;
        memset(t->quiet, 0xFF, sizeof t->quiet);
        for (uint32_t i = 0u; i < size; i++) t->quiet[(low + i) & 0xFFFFu] = 0u;
        size_t k = g_field_count;
        for (size_t i = 0u; i < t->count; i++) {
            const uint16_t at = t->touched[i];
            if (t->how[at] != READ || STACK(at)) continue;
            t->quiet[at] = 0u;
            if (dead(at)) {
                g_reads_dead[t->by[at] >> 1] = true;
                continue;
            }
            add_field(p, p == 0u ? FIELD : FIELD_AFTER_WAIT, t->by[at], at, p != 0u && at == WAIT_FLAG ? 0u : was[at], &bytes);
        }
        for (; k < g_field_count; k++) g_field_of[g_fields[k].pc >> 1] = 0u;
        add_tried(in, p, &bytes);
        k = g_field_count;
        if (p != 0u) continue;
        for (size_t i = 0u; i < t->count; i++) {
            const uint16_t at = t->touched[i];
            if (t->how[at] != READ || STACK(at) || dead(at) || g_writer[at] == 0u || g_ref.end.wram[at] != in->wram[at]) continue;
            if (is_fixed(g_writer[at]) || is_fixed(t->by[at])) continue;
            back[at] = 0xFFu;
            has_back = true;
            add_field(0u, WRITTEN_BACK, g_writer[at], at, was[at], &bytes);
        }
        for (; k < g_field_count; k++) g_field_of[g_fields[k].pc >> 1] = 0u;
    }
    for (uint32_t i = 0u; i < 0x10000u; i++) {
        only[i] = g_noted[i] != 0u && g_writer[i] == 0u && g_since[0].how[i] == READ && !STACK(i) ? 0xFFu : 0u;
        has_only = has_only || only[i] != 0u;
    }
    show_numbers(in);
    g_change = QUIET;
    (void)changed(in, number, "spoilt");
    g_field_changed = true;
    g_list_since = 0u;
    if (has_back) {
        memcpy(g_list, back, sizeof g_list);
        g_change = LIST;
        (void)changed(in, number, "spoilt");
    }
    if (has_only) {
        memcpy(g_list, only, sizeof g_list);
        g_change = LIST;
        (void)changed(in, number, "spoilt");
    }
    for (size_t i = 0u; i < g_field_count; i++) {
        const field_t *const f = &g_fields[i];
        const uint32_t first = g_bytes[f->first].at;
        for (unsigned w = 0u; w < WAYS; w++) {
            const bool tried = f->kind >= KINDS;
            uint8_t *const done = tried ? tried_done(f->kind - KINDS, f, w) : &g_done[f->kind][w][f->pc >> 1];
            if (*done >= (tried ? TRIED : CHANGES)) continue;
            memset(g_list, 0, sizeof g_list);
            uint8_t set = 0u;
            for (uint32_t b = f->first; b != 0u; b = g_bytes[b].next) {
                g_list[g_bytes[b].at] = k_ways[w].all | (k_ways[w].was & g_bytes[b].was);
                set |= g_bytes[b].was;
            }
            if (k_ways[w].was != 0u && set == 0u) continue; /* 0 already */
            g_list[first] ^= k_ways[w].first;
            g_list[g_bytes[f->last].at] ^= k_ways[w].last;
            g_list_since = f->since;
            g_change = LIST;
            char what[96];
            snprintf(what, sizeof what, "$FF%04X changed at %s%.0u, for $%06X:", (unsigned)first, f->since == 0u ? "the entry" : "frame wait ",
                     (unsigned)f->since, (unsigned)f->pc);
            const int is = changed(in, number, what);
            g_counted[f->pc >> 1] |= is != 0 ? 2u : 1u;
            if (tried) *done += is != 0;
            else *done = (uint8_t)(is != 0 && (f->kind != WRITTEN_BACK || (g_ran[f->pc >> 1] & 1u) != 0u) ? *done + PASSED : *done + 1);
        }
    }
    g_field_changed = false;
}

/* --- numbers of one edition --- */
static struct {
    uint32_t pc, size;
    uint8_t other[10];
    bool shown;
} g_numbers[256];
static size_t g_number_count;

/* Whether the original ends otherwise than in `was`, as far as the C is held to it. */
static bool ends_otherwise(const replay_state_t *in, const replay_result_t *was) {
    if (!g_ref.supported) return false; /* nobody knows what the C would do */
    const uint32_t low = (was->stack_low < g_ref.stack_low ? was->stack_low : g_ref.stack_low) & 0xFFFFu, high = in->a[7] & 0xFFFFu;
    for (size_t i = 0u; i < g_return_count; i++) {
        if (((reg_get(&was->end, g_returns[i].reg) ^ reg_get(&g_ref.end, g_returns[i].reg)) & g_returns[i].mask) != 0u) return true;
    }
    if (was->end.pc != g_ref.end.pc || !same_accesses(was->writes, was->write_count, g_ref.writes, g_ref.write_count)) return true;
    for (uint32_t i = 0u; i < 0x10000u; i++) {
        if (was->end.wram[i] != g_ref.end.wram[i] && !(i >= low && i < high) && !dead(i)) return true;
    }
    return false;
}

static void show_numbers(const replay_state_t *in) {
    static replay_result_t was;
    size_t todo[sizeof g_numbers / sizeof g_numbers[0]], count = 0u;
    for (size_t i = 0u; i < g_number_count; i++) {
        if (!g_numbers[i].shown && (g_ran[g_numbers[i].pc >> 1] & 1u) != 0u) todo[count++] = i;
    }
    if (count == 0u) return;
    was = g_ref;
    for (size_t i = 0u; i < count; i++) {
        const size_t k = todo[i];
        uint8_t own[sizeof g_numbers[k].other];
        memcpy(own, g_rom + g_numbers[k].pc, g_numbers[k].size);
        memcpy(g_rom + g_numbers[k].pc, g_numbers[k].other, g_numbers[k].size);
        reference(in);
        memcpy(g_rom + g_numbers[k].pc, own, g_numbers[k].size);
        g_numbers[k].shown = ends_otherwise(in, &was);
    }
}

/* --- arguments ---
 * A data register that was 0 in every replay, and that the original does not read for nothing: an
 * argument that the C may have left out. */
enum { SAMPLES = 8 }; /* and every state with an instruction that none before had run */
static replay_state_t *g_sample;
static size_t g_samples;
static uint32_t g_reg_seen[8];

static void see_registers(const replay_state_t *in) {
    for (unsigned r = 0u; r < 8u; r++) g_reg_seen[r] |= in->d[r];
    if (!g_ref.supported) return;
    bool more = g_samples < SAMPLES;
    for (size_t i = 0u; i < g_ran_count; i++) {
        more = more || (g_ran[g_ran_now[i] >> 1] & 4u) == 0u;
        g_ran[g_ran_now[i] >> 1] |= 4u;
    }
    if (!more) return;
    g_sample = realloc(g_sample, (g_samples + 1u) * sizeof *g_sample);
    if (g_sample == NULL) abort();
    g_sample[g_samples++] = *in;
}
static bool arguments_tried(void) {
    static replay_result_t was;
    bool good = true;
    for (unsigned r = 0u; r < 8u; r++) {
        bool read = false;
        for (size_t i = 0u; i < g_samples && g_reg_seen[r] == 0u && !read; i++) {
            replay_state_t *const s = &g_sample[i];
            reference(s);
            was = g_ref;
            for (unsigned k = 0u; k < 2u && !read; k++) {
                s->d[r] = k == 0u ? 1u : 0x1234u;
                reference(s);
                s->d[r] = 0u;
                /* The value itself can still be in the register at the end. */
                reg_set(&g_ref.end, r, reg_get(&was.end, r));
                read = ends_otherwise(s, &was);
            }
        }
        if (!read) continue;
        printf("  D%u is 0 in every replay, and the original reads it: try another value\n", r);
        good = false;
    }
    return good;
}

/* --- chosen values --- */

static uint32_t g_random = 0x43u;
static uint32_t random32(void) {
    g_random ^= g_random << 13;
    g_random ^= g_random >> 17;
    return g_random ^= g_random << 5;
}

/* One value of a --try: TARGET.SIZE=VALUE, all hexadecimal. TARGET is D3, A0, FFF705 or
 * A0+4E (work RAM where A0 points); SIZE b, w or l. VALUE is a number, LO..HI or LO..HI/STEP
 * (each value in turn, with each of the others), or ? (random). TARGET.SIZE+=VALUE adds to what is
 * there, so that a pointer into the cartridge can move in every edition. TARGET.SIZE!=VALUE leaves out the
 * states in which it has that value (before the others are set). */
typedef struct {
    int reg;         /* 0-15, -1 none: work RAM at `at`, plus register `base` if not -1 */
    int base;
    uint32_t at;
    unsigned size;
    uint32_t lo, hi, step;
    bool random, unless, add;
} set_t;

static set_t set_parse(const char *s, size_t n) {
    char text[96];
    if (n >= sizeof text) goto bad;
    memcpy(text, s, n);
    text[n] = '\0';
    char *eq = strchr(text, '=');
    set_t v = {.reg = -1, .base = -1, .step = 1u};
    v.unless = eq != NULL && eq != text && eq[-1] == '!';
    v.add = eq != NULL && eq != text && eq[-1] == '+';
    if (v.unless || v.add) memmove(eq - 1, eq, strlen(eq) + 1u), eq--;
    if (eq == NULL || eq - text < 3 || eq[-2] != '.') goto bad;
    v.size = eq[-1] == 'b' ? 1u : eq[-1] == 'w' ? 2u : eq[-1] == 'l' ? 4u : 0u;
    if (v.size == 0u) goto bad;
    eq[-2] = '\0';
    const char *t = text;
    if ((t[0] == 'D' || t[0] == 'A') && t[1] >= '0' && t[1] <= '7' && (t[2] == '\0' || t[2] == '+')) {
        const int r = (t[0] == 'A' ? 8 : 0) + (t[1] - '0');
        if (t[2] == '\0') v.reg = r;
        else v.base = r;
        t += t[2] == '\0' ? 2 : 3;
    }
    char *end;
    if (v.reg < 0) {
        v.at = (uint32_t)strtoul(t, &end, 16);
        if (*end != '\0' || end == t || (v.base < 0 && v.at < 0xFF0000u)) goto bad;
    }
    if (strcmp(eq + 1, "?") == 0) {
        v.random = true;
        return v;
    }
    v.lo = v.hi = (uint32_t)strtoul(eq + 1, &end, 16);
    if (end == eq + 1) goto bad;
    if (strncmp(end, "..", 2) == 0) {
        t = end + 2;
        v.hi = (uint32_t)strtoul(t, &end, 16);
        if (end == t) goto bad;
        if (*end == '/') v.step = (uint32_t)strtoul(end + 1, &end, 16);
    }
    if (*end != '\0' || v.step == 0u || v.hi < v.lo || (v.size != 4u && v.hi >> 8u * v.size != 0u)) goto bad;
    return v;
bad:
    fprintf(stderr, "not a value to try: %.*s\n", (int)n, s);
    exit(2);
}

/* Not reg_get(), whose 15 is the flags: here it is A7. */
static uint32_t in_register(int r, const replay_state_t *s) { return r < 8 ? s->d[r] : s->a[r - 8]; }
static uint32_t place(const set_t *v, const replay_state_t *s) { return v->at + (v->base < 0 ? 0u : in_register(v->base, s)); }
static uint32_t get_value(const set_t *v, const replay_state_t *s) {
    if (v->reg >= 0) return in_register(v->reg, s) & (0xFFFFFFFFu >> (32u - 8u * v->size));
    const uint32_t at = place(v, s);
    uint32_t is = 0u;
    for (unsigned i = 0; i < v->size; i++) is = is << 8 | s->wram[(at + i) & 0xFFFFu];
    return is;
}

static void set_apply(const set_t *v, uint32_t value, replay_state_t *s) {
    if (v->add) value += get_value(v, s);
    if (v->reg >= 0) {
        uint32_t *const r = v->reg < 8 ? &s->d[v->reg] : &s->a[v->reg - 8];
        const uint32_t mask = v->size == 4u ? 0xFFFFFFFFu : v->size == 2u ? 0xFFFFu : 0xFFu;
        *r = (*r & ~mask) | (value & mask);
        return;
    }
    const uint32_t at = place(v, s);
    for (unsigned i = 0; i < v->size; i++) s->wram[(at + i) & 0xFFFFu] = (uint8_t)(value >> 8u * (v->size - 1u - i));
}

typedef struct {
    replay_state_t *at;
    size_t count;
} captures_t;

static void read_captures(const char *path, captures_t *into) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) return; /* the entry never ran on that route */
    replay_state_t s;
    while (fread(&s, sizeof s, 1u, f) == 1u) {
        into->at = realloc(into->at, (into->count + 1u) * sizeof s);
        if (into->at == NULL) abort();
        into->at[into->count++] = s;
    }
    fclose(f);
}

/* Replays of `text`: values as above; "x20" repeats each 20 times, for random ones. */
static void try_out(const captures_t *from, const char *text) {
    static uint64_t tries;
    set_t sets[MOST_SETS];
    size_t count = 0u;
    tries++;
    unsigned long repeat = 1u;
    const unsigned long passed = g_passed;
    for (const char *s = text; *s != '\0';) {
        const size_t n = strcspn(s, " ");
        if (n > 1u && s[0] == 'x' && isdigit((unsigned char)s[1])) repeat = strtoul(s + 1, NULL, 10);
        else if (n != 0u) {
            if (count == MOST_SETS) too_many("values on a line of @try");
            sets[count++] = set_parse(s, n);
        }
        s += n + (s[n] == ' ');
    }
    const replay_state_t **const fit = malloc((from->count + 1u) * sizeof *fit);
    if (fit == NULL) abort();
    size_t fits = 0u;
    for (size_t c = 0; c < from->count; c++) {
        bool out = false;
        for (size_t i = 0; i < count; i++) out = out || (sets[i].unless && get_value(&sets[i], &from->at[c]) == sets[i].lo);
        if (!out) fit[fits++] = &from->at[c];
    }
    const size_t most = fits < TRY_CAPTURES ? fits : TRY_CAPTURES;
    for (size_t c = 0; c < most; c++) {
        const replay_state_t *const base = fit[c * fits / most];
        for (unsigned long r = 0; r < repeat; r++) {
            uint32_t value[MOST_SETS];
            g_combination = tries << 22;
            for (size_t i = 0; i < count; i++) value[i] = sets[i].lo;
            for (;;) {
                static replay_state_t s;
                s = *base;
                s.pc = g_entry;
                g_set_count = 0u;
                g_combination++;
                for (size_t i = 0; i < count; i++) {
                    if (sets[i].unless) continue;
                    set_apply(&sets[i], sets[i].random ? random32() : value[i], &s);
                    if (sets[i].reg < 0 && !sets[i].random) {
                        g_sets[g_set_count].at = place(&sets[i], &s);
                        g_sets[g_set_count++].size = sets[i].size;
                    }
                }
                const unsigned long number = g_total; /* other answers of the devices each time */
                if (check(&s, number, "try", false)) {
                    see_registers(&s);
                    if (!g_ref_waited && g_ref.supported) spoil_returns(&s);
                    again(&s, number);
                }
                size_t i = 0u;
                while (i < count && (sets[i].random || sets[i].hi - value[i] < sets[i].step)) value[i] = sets[i].lo, i++;
                if (i == count) break;
                value[i] += sets[i].step;
            }
        }
    }
    free(fit);
    if (g_passed == passed) {
        printf("  no replay of the try passed: %s\n", text);
        g_missing_returns++;
    }
}

static uint8_t *read_file(const char *path, size_t *size) {
    FILE *f = fopen(path, "rb");
    if (f == NULL || fseek(f, 0, SEEK_END) != 0) {
        perror(path);
        exit(2);
    }
    *size = (size_t)ftell(f);
    rewind(f);
    uint8_t *const p = malloc(*size + 1u);
    if (p == NULL || fread(p, 1u, *size, f) != *size) exit(2);
    fclose(f);
    return p;
}

int main(int argc, char **argv) {
    if (argc < 7) {
        fprintf(stderr, "Usage: %s ROW ENTRY ROM PACKS WHOLE RAN CAPTURES... [options]; see the source\n", argv[0]);
        return 2;
    }
    for (size_t i = 0; i < g_spec_count; i++) {
        if (strcmp(g_specs[i].row, argv[1]) == 0) g_spec = g_specs[i].fn;
    }
    if (g_spec == NULL) {
        fprintf(stderr, "no spec SOR3_SPEC(%s)\n", argv[1]);
        return 2;
    }
    g_entry = (uint32_t)strtoul(argv[2], NULL, 16);
    g_rom = read_file(argv[3], &g_rom_size);
    size_t packs_size;
    uint8_t *const packs = read_file(argv[4], &packs_size);
    g_whole = read_file(argv[5], &g_whole_size);
    static captures_t own;
    int i = 7;
    for (; i < argc && strncmp(argv[i], "--", 2) != 0; i++) read_captures(argv[i], &own);
    const char *tries[64][2];
    size_t try_count = 0u;
    for (; i < argc; i++) {
        const int left = argc - i - 1;
        if (strcmp(argv[i], "--try") == 0 && left >= 2 && try_count < 64u) {
            tries[try_count][0] = argv[++i];
            tries[try_count++][1] = argv[++i];
        } else if (strcmp(argv[i], "--returns") == 0 && left >= 1) {
            g_return_count = reg_list(argv[++i], g_returns, 32u);
        } else if (strcmp(argv[i], "--unread") == 0 && left >= 1) {
            g_unread_count = reg_list(argv[++i], g_unread, 32u);
        } else if (strcmp(argv[i], "--dead") == 0 && left >= 2 && g_deads < 16u) {
            g_dead[g_deads][0] = (uint32_t)strtoul(argv[++i], NULL, 16) & 0xFFFFu;
            g_dead[g_deads++][1] = (uint32_t)strtoul(argv[++i], NULL, 16) & 0xFFFFu;
        } else if (strcmp(argv[i], "--number") == 0 && left >= 2 && g_number_count < 256u && strlen(argv[i + 2]) <= 20u) {
            g_numbers[g_number_count].pc = (uint32_t)strtoul(argv[++i], NULL, 16);
            const char *hex = argv[++i];
            for (unsigned byte; sscanf(hex, "%2x", &byte) == 1; hex += 2) {
                g_numbers[g_number_count].other[g_numbers[g_number_count].size++] = (uint8_t)byte;
            }
            g_number_count++;
        } else if (strcmp(argv[i], "--fixed") == 0 && left >= 1) {
            g_fixed[(strtoul(argv[++i], NULL, 16) & 0x3FFFFFu) >> 1] = true;
        } else if (strcmp(argv[i], "--waits") == 0 && left >= 1) {
            g_wait_max = (uint32_t)strtoul(argv[++i], NULL, 10);
        } else if (strcmp(argv[i], "--leaves") == 0 && left >= 1) {
            g_leaves = (int)reg_parse(argv[i + 1], strlen(argv[i + 1])).reg - 8;
            i++;
        } else if (strcmp(argv[i], "--faults") == 0 && left >= 1) {
            g_fault_at = (uint32_t)strtoul(argv[++i], NULL, 16);
        } else if (strcmp(argv[i], "--interrupt") == 0) {
            replay_frame = 6u;
        } else if (strcmp(argv[i], "--stuck") == 0) {
            replay_stuck = true;
        } else if (strcmp(argv[i], "--pad6") == 0) {
            replay_pad6 = true;
        } else if (strcmp(argv[i], "--unreplayable") == 0) {
            g_unreplayable = true;
        } else if (strcmp(argv[i], "--late") == 0) {
            g_late = true;
        } else {
            fprintf(stderr, "unknown option %s\n", argv[i]);
            return 2;
        }
    }
    if (own.count == 0u && try_count == 0u) {
        printf("  no capture, and no @try from a row that has one: nothing to run\n");
        return 1;
    }
    replay_device_reads = true;
    sat_spak_t all;
    if (sat_spak_open(&all, packs, (uint32_t)packs_size) != SAT_SPAK_OK || all.edition >= SOR3_EDITIONS) {
        fprintf(stderr, "%s: not SoR3's packs\n", argv[4]);
        return 2;
    }
    sor3_edition = all.edition;
    g_wait_poll = sor3_edition == SOR3_JP ? 0x00220Au : 0x0011C0u;
    g_frames = calloc(g_wait_max + 1u, sizeof *g_frames);
    g_since = calloc(g_wait_max + 1u, sizeof *g_since);
    if (g_frames == NULL || g_since == NULL) abort();
    for (uint32_t k = 0u; k < g_wait_max; k++) {
        g_frames[k].wram = malloc(sizeof g_wram);
        if (g_frames[k].wram == NULL) abort();
    }
    sor3_late_slots = malloc(SOR3_LATE_SLOTS * SOR3_LATE_SLOT_BYTES);
    for (uint32_t k = 0; k < all.count && !g_late; k++) {
        const uint8_t *const e = all.index + 16u * k;
        if (!sor3_pack_open(all.data + sor3_be32(e + 8), sor3_be32(e + 12))) {
            fprintf(stderr, "%s: pack %04X does not open\n", argv[4], (unsigned)sor3_be32(e));
            return 2;
        }
    }
    if (!sor3_packs_ready()) {
        fprintf(stderr, "%s: too many spans\n", argv[4]);
        return 2;
    }

    size_t followed = own.count < FOLLOWED ? own.count : FOLLOWED;
    uint32_t *const callers = malloc((own.count + 1u) * sizeof *callers);
    size_t caller_count = 0u;
    bool *const held = calloc(own.count + 1u, sizeof *held); /* the captures that passed */
    if (callers == NULL || held == NULL) abort();
    for (size_t c = 0; c < own.count; c++) {
        const bool spread = followed != 0u && c * followed / own.count != (c + 1u) * followed / own.count;
        if (!check(&own.at[c], c, "capture", true)) continue;
        held[c] = true;
        see_registers(&own.at[c]);
        if (g_ref_waited || !g_ref.supported || g_late) continue;
        size_t k = 0u;
        while (k < caller_count && callers[k] != g_ref.end.pc) k++;
        if (k == caller_count || spread) {
            if (k == caller_count) callers[caller_count++] = g_ref.end.pc;
            find_live(&own.at[c]);
            spoil_returns(&own.at[c]);
        }
    }
    free(callers);
    const unsigned long plain = g_total, plain_out = g_left_out;
    bool good = g_passed + g_left_out == g_total && (plain_out == 0u || (g_unreplayable && 2u * plain_out <= plain));
    g_trying = true; /* from here on data may come late, which would hide a pack that lacks a capture's */
    for (size_t c = 0; c < own.count && !g_late; c++) {
        bool says;
        if (!held[c]) continue;
        replay_read_seed = (uint32_t)c;
        reference(&own.at[c]);
        (void)candidate(&own.at[c], &g_ref, &says);
        again(&own.at[c], c);
    }
    free(held);
    for (size_t t = 0; t < try_count; t++) {
        captures_t from = own;
        if (strcmp(tries[t][0], "-") != 0) {
            from = (captures_t){NULL, 0u};
            char *const list = strdup(tries[t][0]);
            if (list == NULL) abort();
            for (char *p = strtok(list, ","); p != NULL; p = strtok(NULL, ",")) read_captures(p, &from);
        }
        try_out(&from, tries[t][1]);
    }
    good = good && g_passed + g_left_out == g_total && g_passed != 0u && g_missing_returns == 0u;
    for (size_t k = 0; k < g_return_count && !g_late; k++) {
        for (unsigned part = 0u; part < 3u; part++) {
            if (g_return_seen[k][part] || return_part(k, part) == 0u) continue;
            printf("  the spec does not compare what @returns names: %s\n", reg_name(g_returns[k].reg, return_part(k, part)));
            good = false;
        }
    }
    for (size_t k = 0; k < g_number_count && !g_late; k++) {
        if (g_numbers[k].shown) continue;
        printf("  with the USA's number at $%06X every replay ends the same: try a value that shows it\n", (unsigned)g_numbers[k].pc);
        good = false;
    }
    if (!g_late && !arguments_tried()) good = false;
    if (g_fault_at != 0u && g_faults == 0u) {
        printf("  no replay came to the fault at $%06X\n", (unsigned)g_fault_at);
        good = false;
    }
    for (uint32_t pc = 0u; pc < sizeof g_counted; pc++) {
        if (g_counted[pc] == 1u) printf("  note: no changed value of what $%06X reads or writes back counted, so a wrong width or sign there can pass\n", (unsigned)pc * 2u);
        if (g_reads_dead[pc]) printf("  note: $%06X reads bytes under @dead, which are never changed, so a wrong width or sign there can pass\n", (unsigned)pc * 2u);
    }
    printf("%s: %zu captures, %lu replays, %lu pass, %lu the original cannot run, %lu late reads in tries%s\n", argv[1], own.count, g_total, g_passed,
           g_left_out, g_try_late, good ? "" : " FAIL");
    if (caller_count == 0u && !g_late) printf("  results not checked: no capture\n");
    FILE *const ran = fopen(argv[6], "w");
    if (ran == NULL) return 2;
    for (uint32_t pc = 0; pc < sizeof g_ran; pc++) {
        if (g_ran[pc] & 2u) fprintf(ran, "%06X\n", (unsigned)pc * 2u);
        if (g_kept[pc]) fprintf(ran, "fixed:%06X\n", (unsigned)pc * 2u);
    }
    for (size_t k = 0; k < g_jump_count; k++) {
        if (g_jumps[k].passed) fprintf(ran, "%06X>%06X\n", (unsigned)g_jumps[k].site, (unsigned)g_jumps[k].to);
    }
    fclose(ran);
    return good ? 0 : 1;
}
