/*
 * NATBENCH (EXP-0044): SH-2 time of the second game's native routines
 * (tools/host_ref/sor2_lifted_seed/sor2) against the translator's output and the interpreter,
 * on the calls of one route frame (CALLS.BIN, natbench_format.h, made by
 * tools/host_ref/mdrt/natbench.sh).
 *
 * For every call and every candidate the program restores the call's work
 * RAM and registers (untimed), runs the call and times it with the
 * free-running timer at clock/8 (one tick is 8 SH-2 cycles; a call longer
 * than 65,535 ticks is reported as an overflow):
 *   T  translated: the translator's output for the five entries (transfer
 *      timing), entered as tools/host_ref/mdrt/replay_run.c's candidate aot enters
 *      it: a sentinel return address on the stack, m68k_aot_run, and the
 *      interpreter for anything it leaves
 *   N  native: the routine from sor2_natives[], called as the interpreter's
 *      hook calls it, then the RTS
 *   L  native without condition-code bookkeeping: the same sources built
 *      with nat_set_ccr compiled out (natbench_lean.h); its SR is not
 *      checked
 *   I  interpreter: m68k_step until the return, as the reference ran
 * Cold: the cache invalidated (cpu_cache_purge) just before the run, as
 * after enough other code ran to evict its 4 KiB. Warm: the mean of 16
 * runs that follow it, each restored first; the restore reads its sources
 * through the cache-through mirror so that it leaves the cache as it was.
 * Interrupts are masked while measuring. The empty timed region is
 * measured the same way and subtracted.
 *
 * Self-check after the cold run and the last warm run of every call:
 * work RAM checksum, D0-D7, A0-A7, PC and SR against the host
 * interpreter's; a native's returned cycles against the reference's. A
 * separate untimed pass runs the native sources built with
 * NAT_CHECK_ALIGN (natbench_check.h) and counts misaligned accesses.
 *
 * CALLS.BIN is read into Low work RAM. The cartridge pages the calls read
 * sit in High work RAM at their own offsets from one base, through its
 * mirrors (natbench_format.h); the CPU's fast_rom pointer is that base
 * minus win_lo, so it is valid only for addresses in the window.
 *
 * Results fill three screens, switched by any pad 1 button and every
 * 3 seconds.
 */
#include <yaul.h>

#include <string.h>

#include "m68k.h"
#include "natbench_format.h"
#include "sor2/sor2.h"

#define CT(address) ((uintptr_t)(address) | CPU_CACHE_THROUGH)

enum {
    LOW_WRAM = 0x00200000,
    HIGH_WRAM = 0x06000000,
    HEAP_MARGIN = 0x10000, /* above .bss, for Yaul's heap */
    CANDIDATES = 4,
    WARM_RUNS = 16,
    MAX_CALLS = 128,
    SWITCH_VBLANKS = 180,
    LINES = 28,
    LINE_CAP = 41,
    MAX_STEPS = 1000000,
    FTCSR_OVF = 0x02,
    FTCSR_CCLRA = 0x01,
};

/* Must not hold a block: no 68000 code is there (replay_run.c). */
#define SENTINEL 0x00FFFFFEu

enum { C_T, C_N, C_L, C_I, C_EMPTY };
static const char k_cand_name[CANDIDATES] = { 'T', 'N', 'L', 'I' };
static const uint32_t k_entries[NB_ROUTINES] = {
    0x020D0Eu, 0x020DF4u, 0x021DD8u, 0x021E98u, 0x021F6Au,
};

extern uint32_t m68k_aot_run(m68k_t *cpu, uint32_t max_cycles);
extern const uint8_t m68k_aot_timing;
extern const uint32_t mdrt_test_points[];
extern const uint32_t mdrt_test_point_count;
extern const m68k_native_entry_t lean_natives[];
extern const uint32_t lean_native_count;
extern const m68k_native_entry_t chk_natives[];
extern const uint32_t chk_native_count;

static uint8_t *const g_file = (uint8_t *)LOW_WRAM; /* CALLS.BIN */
static uint8_t g_wram[0x10000] __aligned(16);
static m68k_t g_cpu;

static uint32_t g_calls;
static uint32_t g_frame;
static uint32_t g_lo;
static uint32_t g_hi;
static uint32_t g_shift; /* where the cartridge pages sit (place_pages) */
static const uint8_t *g_calls_rec;
static const uint8_t *g_diffs;
static const uint8_t *g_base;

/* Per candidate and call: ticks cold, the sum of the warm runs' ticks. */
static uint16_t g_cold[CANDIDATES][MAX_CALLS];
static uint32_t g_warm[CANDIDATES][MAX_CALLS];
static uint32_t g_empty_sum; /* WARM_RUNS empty regions */
static uint32_t g_bad_call[CANDIDATES]; /* first failing call + 1, or 0 */
static uint32_t g_bad_what[CANDIDATES];
static uint32_t g_overflows[CANDIDATES];
static uint32_t g_cycles_off[CANDIDATES]; /* native cycle counts off the reference */
static uint32_t g_align_fails;
static uint32_t g_align_bad_call; /* the check pass's first failing call + 1 */
static uint32_t g_bus_bad;

static char g_lines[3][LINES][LINE_CAP];
static volatile uint32_t g_vblanks;

static uint32_t be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static uint32_t rec(uint32_t call, uint32_t field) {
    return be32(g_calls_rec + (call * NB_CALL_WORDS + field) * 4u);
}

/* --- the bus: work RAM and the window are on the fast paths ------------ */

static uint8_t bus_r8(void *ctx, uint32_t a) { (void)ctx; (void)a; g_bus_bad++; return 0u; }
static uint16_t bus_r16(void *ctx, uint32_t a) { (void)ctx; (void)a; g_bus_bad++; return 0u; }
static uint32_t bus_r32(void *ctx, uint32_t a) { (void)ctx; (void)a; g_bus_bad++; return 0u; }
static void bus_w8(void *ctx, uint32_t a, uint8_t v) { (void)ctx; (void)a; (void)v; g_bus_bad++; }
static void bus_w16(void *ctx, uint32_t a, uint16_t v) { (void)ctx; (void)a; (void)v; g_bus_bad++; }
static void bus_w32(void *ctx, uint32_t a, uint32_t v) { (void)ctx; (void)a; (void)v; g_bus_bad++; }

void nat_align_fail(const void *p, unsigned width);
void
nat_align_fail(const void *p, unsigned width)
{
    (void)p;
    (void)width;
    g_align_fails++;
}

/* --- state ------------------------------------------------------------- */

static uint32_t wram32(uint32_t addr) {
    return be32(g_wram + (addr & 0xFFFFu));
}

/* Work RAM at the call's entry, read through the cache-through mirror. */
static void restore_wram(uint32_t call) {
    const uint32_t *src = (const uint32_t *)CT(g_base);
    uint32_t *dst = (uint32_t *)(void *)g_wram;
    for (uint32_t i = 0; i < 0x10000u / 4u; i++) {
        dst[i] = src[i];
    }
    const uint8_t *d = (const uint8_t *)CT(g_diffs + rec(call, NB_C_DIFF_OFF));
    const uint8_t *end = d + rec(call, NB_C_DIFF_BYTES);
    while (d < end) {
        const uint32_t head = be32(d);
        const uint32_t off = head >> 16;
        const uint32_t len = head & 0xFFFFu;
        for (uint32_t i = 0; i < len; i++) {
            g_wram[off + i] = d[4u + i];
        }
        d += 4u + ((len + 3u) & ~3u);
    }
}

static void setup_cpu(uint32_t call) {
    m68k_bus_t bus = { 0 };
    bus.read8 = bus_r8;
    bus.read16 = bus_r16;
    bus.read32 = bus_r32;
    bus.write8 = bus_w8;
    bus.write16 = bus_w16;
    bus.write32 = bus_w32;
    /* Valid only for 68000 addresses in [g_lo, g_hi) (setup). */
    bus.fast_rom = (const uint8_t *)(uintptr_t)((uint32_t)HIGH_WRAM + g_shift - g_lo);
    bus.fast_rom_size = g_hi;
    bus.fast_wram = g_wram;
    m68k_init(&g_cpu, &bus);
    m68k_set_timing(&g_cpu, (m68k_timing_t)MDRT_TIMING);
    m68k_set_test_points(&g_cpu, mdrt_test_points, mdrt_test_point_count);
    for (unsigned k = 0; k < 8u; k++) {
        g_cpu.d[k] = rec(call, NB_C_D + k);
        g_cpu.a[k] = rec(call, NB_C_A + k);
    }
    g_cpu.sr = (uint16_t)rec(call, NB_C_SR);
    g_cpu.ssp = g_cpu.a[7];
    g_cpu.usp = g_cpu.a[7];
    g_cpu.pc = rec(call, NB_C_PC);
    g_cpu.irq_on_run_only = true;
}

static m68k_native_fn native_of(const m68k_native_entry_t *table, uint32_t count, uint32_t pc) {
    for (uint32_t i = 0; i < count; i++) {
        if (table[i].pc == pc) return table[i].fn;
    }
    return NULL;
}

/* --- the candidates: set up (untimed), run (timed), finish (untimed) ---- */

typedef struct {
    uint32_t ret;          /* the caller's return address */
    uint32_t sp;           /* A7 after the return */
    uint32_t slot_saved;   /* translated: the stack slot's original bytes */
    m68k_native_fn fn;
    uint32_t native_cycles;
    bool done;
} run_t;

static void prepare(unsigned cand, uint32_t call, run_t *r) {
    restore_wram(call);
    setup_cpu(call);
    *r = (run_t){ 0 };
    const uint32_t a7 = g_cpu.a[7];
    r->ret = wram32(a7) & 0x00FFFFFFu;
    r->sp = a7 + 4u;
    if (cand == C_T) {
        m68k_set_aot(&g_cpu, m68k_aot_run);
        uint8_t *slot = g_wram + (a7 & 0xFFFFu);
        r->slot_saved = be32(slot);
        slot[0] = (uint8_t)(SENTINEL >> 24);
        slot[1] = (uint8_t)(SENTINEL >> 16);
        slot[2] = (uint8_t)(SENTINEL >> 8);
        slot[3] = (uint8_t)SENTINEL;
    } else if (cand == C_N) {
        r->fn = native_of(sor2_natives, sor2_native_count, g_cpu.pc);
    } else if (cand == C_L) {
        r->fn = native_of(lean_natives, lean_native_count, g_cpu.pc);
    }
}

static void __attribute__((noinline)) run(unsigned cand, run_t *r) {
    m68k_t *const cpu = &g_cpu;
    switch (cand) {
    case C_T:
        for (uint32_t n = 0; n < MAX_STEPS && !cpu->faulted; n++) {
            if ((cpu->pc & 0x00FFFFFFu) == SENTINEL && cpu->a[7] == r->sp) {
                r->done = true;
                break;
            }
            if (cpu->aot_run(cpu, UINT32_C(1) << 24) == 0u) {
                (void)m68k_step(cpu);
            }
        }
        break;
    case C_N:
    case C_L:
        if (r->fn != NULL) {
            /* As the hook: the routine, its cycles, then the RTS. */
            r->native_cycles = r->fn(cpu);
            cpu->cycles += r->native_cycles + 16u;
            const uint8_t *p = cpu->bus.fast_wram + (cpu->a[7] & 0xFFFFu);
            cpu->pc = ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
            cpu->a[7] += 4u;
            r->done = !cpu->faulted;
        }
        break;
    case C_EMPTY:
        break;
    default:
        for (uint32_t n = 0; n < MAX_STEPS && !cpu->faulted; n++) {
            (void)m68k_step(cpu);
            if ((cpu->pc & 0x00FFFFFFu) == r->ret && cpu->a[7] == r->sp) {
                r->done = true;
                break;
            }
        }
        break;
    }
}

static void finish(unsigned cand, run_t *r) {
    if (cand == C_T && r->done) {
        g_cpu.pc = r->ret;
        uint8_t *slot = g_wram + ((g_cpu.a[7] - 4u) & 0xFFFFu);
        if (be32(slot) == SENTINEL) {
            slot[0] = (uint8_t)(r->slot_saved >> 24);
            slot[1] = (uint8_t)(r->slot_saved >> 16);
            slot[2] = (uint8_t)(r->slot_saved >> 8);
            slot[3] = (uint8_t)r->slot_saved;
        }
    }
}

static uint32_t checksum_wram(void) {
    const uint32_t *w = (const uint32_t *)CT(g_wram);
    uint32_t h = 2166136261u;
    for (uint32_t i = 0; i < 0x10000u / 4u; i++) {
        h = (h ^ w[i]) * 16777619u;
    }
    return h;
}

/* 0 when the run ended as the reference; else bits: 1 not returned or
 * faulted, 2 registers or PC, 4 SR, 8 work RAM, 16 bus access. */
static uint32_t check(unsigned cand, uint32_t call, const run_t *r, uint32_t bus_before) {
    uint32_t what = 0u;
    if (!r->done || g_cpu.faulted) what |= 1u;
    for (unsigned k = 0; k < 8u; k++) {
        if (g_cpu.d[k] != rec(call, NB_C_END_D + k) || g_cpu.a[k] != rec(call, NB_C_END_A + k)) {
            what |= 2u;
        }
    }
    if ((g_cpu.pc & 0x00FFFFFFu) != rec(call, NB_C_END_PC)) what |= 2u;
    const uint32_t sr_mask = cand == C_L ? 0xFFE0u : 0xFFFFu;
    if ((g_cpu.sr & sr_mask) != (rec(call, NB_C_END_SR) & sr_mask)) what |= 4u;
    if (checksum_wram() != rec(call, NB_C_REF_CHK)) what |= 8u;
    if (g_bus_bad != bus_before) what |= 16u;
    if ((cand == C_N || cand == C_L) && r->native_cycles + 16u != rec(call, NB_C_REF_CYCLES)) {
        g_cycles_off[cand]++;
    }
    return what;
}

static uint16_t timed(unsigned cand, run_t *r, bool *ovf) {
    cpu_frt_count_set(0);
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~(FTCSR_OVF | FTCSR_CCLRA));
    run(cand, r);
    const uint16_t ticks = cpu_frt_count_get();
    *ovf |= (MEMORY_READ(8, CPU(FTCSR)) & FTCSR_OVF) != 0u;
    return ticks;
}

static void measure(void) {
    /* The empty timed region (the timer, the call and the dispatch), warm. */
    for (unsigned i = 0; i <= WARM_RUNS; i++) {
        run_t r = { 0 };
        bool ovf = false;
        const uint16_t ticks = timed(C_EMPTY, &r, &ovf);
        if (i > 0u) g_empty_sum += ticks;
    }
    for (unsigned cand = 0; cand < CANDIDATES; cand++) {
        for (uint32_t call = 0; call < g_calls; call++) {
            run_t r;
            bool ovf = false;
            prepare(cand, call, &r);
            uint32_t bus_before = g_bus_bad;
            cpu_cache_purge();
            g_cold[cand][call] = timed(cand, &r, &ovf);
            finish(cand, &r);
            uint32_t what = check(cand, call, &r, bus_before);
            uint32_t sum = 0u;
            for (unsigned k = 0; k < WARM_RUNS; k++) {
                prepare(cand, call, &r);
                bus_before = g_bus_bad;
                sum += timed(cand, &r, &ovf);
                finish(cand, &r);
            }
            g_warm[cand][call] = sum;
            what |= check(cand, call, &r, bus_before);
            g_overflows[cand] += ovf;
            if (what != 0u && g_bad_call[cand] == 0u) {
                g_bad_call[cand] = call + 1u;
                g_bad_what[cand] = what;
            }
        }
    }
    /* Alignment: the native sources built with NAT_CHECK_ALIGN, untimed. */
    const uint32_t cycles_off = g_cycles_off[C_N];
    for (uint32_t call = 0; call < g_calls; call++) {
        run_t r;
        prepare(C_N, call, &r);
        r.fn = native_of(chk_natives, chk_native_count, g_cpu.pc);
        const uint32_t before = g_align_fails;
        const uint32_t bus_before = g_bus_bad;
        run(C_N, &r);
        if ((check(C_N, call, &r, bus_before) != 0u || g_align_fails != before) &&
            g_align_bad_call == 0u) {
            g_align_bad_call = call + 1u;
        }
    }
    g_cycles_off[C_N] = cycles_off;
}

/* --- text ---------------------------------------------------------------- */

typedef struct { char *s; size_t n; } line_t;

static void put_s(line_t *l, const char *t) {
    while (*t != '\0' && l->n + 1u < LINE_CAP) l->s[l->n++] = *t++;
    l->s[l->n] = '\0';
}

/* v right-aligned in `width` columns; with `tenths`, v is in tenths. */
static void put_u(line_t *l, uint32_t v, size_t width, bool tenths) {
    char digits[12];
    size_t n = 0;
    if (tenths) {
        digits[n++] = (char)('0' + v % 10u);
        digits[n++] = '.';
        v /= 10u;
    }
    do {
        digits[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while (v != 0u);
    while (width > n && l->n + 1u < LINE_CAP) {
        l->s[l->n++] = ' ';
        width--;
    }
    while (n > 0u && l->n + 1u < LINE_CAP) l->s[l->n++] = digits[--n];
    l->s[l->n] = '\0';
}

static void put_hex(line_t *l, uint32_t v, unsigned digits) {
    static const char k_hex[] = "0123456789ABCDEF";
    while (digits-- > 0u && l->n + 1u < LINE_CAP) l->s[l->n++] = k_hex[(v >> (4u * digits)) & 15u];
    l->s[l->n] = '\0';
}

static line_t line(unsigned screen, unsigned row) {
    return (line_t){ g_lines[screen][row], 0u };
}

/* SH-2 cycles over a routine's calls (NB_ROUTINES: all calls). */
typedef struct { uint32_t calls, insns, cycles68k, cold[CANDIDATES], warm[CANDIDATES]; } group_t;

static void totals(group_t g[NB_ROUTINES + 1]) {
    memset(g, 0, sizeof(group_t) * (NB_ROUTINES + 1));
    for (uint32_t call = 0; call < g_calls; call++) {
        const uint32_t r = rec(call, NB_C_ROUTINE);
        for (unsigned k = 0; k < 2u; k++) {
            group_t *x = &g[k == 0u ? r : NB_ROUTINES];
            x->calls++;
            x->insns += rec(call, NB_C_REF_INSNS);
            x->cycles68k += rec(call, NB_C_REF_CYCLES);
            for (unsigned c = 0; c < CANDIDATES; c++) {
                /* Ticks x16 less the empty region, then x8 / 16 for cycles. */
                const uint32_t cold16 = 16u * g_cold[c][call];
                const uint32_t warm16 = g_warm[c][call];
                x->cold[c] += (cold16 > g_empty_sum ? cold16 - g_empty_sum : 0u) / 2u;
                x->warm[c] += (warm16 > g_empty_sum ? warm16 - g_empty_sum : 0u) / 2u;
            }
        }
    }
}

static uint32_t per10(uint32_t num, uint32_t den) {
    return den != 0u ? (uint32_t)(((uint64_t)num * 10u + den / 2u) / den) : 0u;
}

static void put_name(line_t *l, unsigned g) {
    if (g == NB_ROUTINES) {
        put_s(l, "ALL   ");
    } else {
        put_hex(l, k_entries[g], 6);
    }
}

static void format(void) {
    static group_t g[NB_ROUTINES + 1];
    totals(g);
    memset(g_lines, 0, sizeof(g_lines));
    unsigned row = 0;
    line_t l;

    /* Screen 1: inputs and checks. */
    l = line(0, row++);
    put_s(&l, "NATBENCH EXP-0044 1/3 FRAME ");
    put_u(&l, g_frame, 0, false);
    l = line(0, row++);
    put_s(&l, "CALLS ");
    put_u(&l, g_calls, 0, false);
    put_s(&l, "  WINDOW ");
    put_hex(&l, g_lo, 6);
    put_s(&l, "-");
    put_hex(&l, g_hi, 6);
    row++;
    l = line(0, row++);
    put_s(&l, "RTN    CALLS 68K INSNS 68K CYCLES");
    for (unsigned k = 0; k <= NB_ROUTINES; k++) {
        l = line(0, row++);
        put_name(&l, k);
        put_u(&l, g[k].calls, 6, false);
        put_u(&l, g[k].insns, 11, false);
        put_u(&l, g[k].cycles68k, 12, false);
    }
    row++;
    l = line(0, row++);
    put_s(&l, "SELF-CHECK VS HOST INTERPRETER");
    for (unsigned c = 0; c < CANDIDATES; c++) {
        l = line(0, row++);
        put_s(&l, "  ");
        l.s[l.n++] = k_cand_name[c];
        put_s(&l, g_bad_call[c] == 0u ? " CHK OK" : " CHK BAD CALL ");
        if (g_bad_call[c] != 0u) {
            put_u(&l, g_bad_call[c] - 1u, 0, false);
            put_s(&l, " WHAT ");
            put_u(&l, g_bad_what[c], 0, false);
        }
        if (g_overflows[c] != 0u) {
            put_s(&l, " OVF ");
            put_u(&l, g_overflows[c], 0, false);
        }
        if (c == C_N || c == C_L) {
            put_s(&l, g_cycles_off[c] == 0u ? " 68K CYC OK" : " 68K CYC OFF ");
            if (g_cycles_off[c] != 0u) put_u(&l, g_cycles_off[c], 0, false);
        }
    }
    l = line(0, row++);
    put_s(&l, "  ALIGN CHECK FAILS ");
    put_u(&l, g_align_fails, 0, false);
    put_s(&l, g_align_bad_call == 0u ? " CHK OK" : " BAD");
    l = line(0, row++);
    put_s(&l, "  BUS ACCESSES OFF FAST PATH ");
    put_u(&l, g_bus_bad, 0, false);
    row++;
    l = line(0, row++);
    put_s(&l, "FRT/8: 1 TICK = 8 SH-2 CYCLES");
    l = line(0, row++);
    put_s(&l, "EMPTY REGION X16 RUNS ");
    put_u(&l, g_empty_sum, 0, false);
    put_s(&l, " TICKS");
    l = line(0, row++);
    put_s(&l, "COLD: CACHE PURGED. WARM: MEAN OF 16");
    l = line(0, row++);
    put_s(&l, "T TRANSLATED N NATIVE L NO CCR I INTERP");
    /* The shortest call (fewest 68000 instructions): mostly per-call cost. */
    uint32_t shortest = 0;
    for (uint32_t call = 1; call < g_calls; call++) {
        if (rec(call, NB_C_REF_INSNS) < rec(shortest, NB_C_REF_INSNS)) shortest = call;
    }
    row++;
    l = line(0, row++);
    put_s(&l, "SHORT CALL ");
    put_u(&l, shortest, 0, false);
    put_s(&l, " ");
    put_hex(&l, rec(shortest, NB_C_PC), 6);
    put_s(&l, " ");
    put_u(&l, rec(shortest, NB_C_REF_INSNS), 0, false);
    put_s(&l, " INSNS WARM CY:");
    l = line(0, row++);
    for (unsigned c = 0; c < CANDIDATES; c++) {
        const uint32_t warm16 = g_warm[c][shortest];
        put_s(&l, " ");
        l.s[l.n++] = k_cand_name[c];
        put_u(&l, (warm16 > g_empty_sum ? warm16 - g_empty_sum : 0u) / 2u, 6, false);
    }

    /* Screen 2: SH-2 cycles over the calls, cold and warm. */
    row = 0;
    l = line(1, row++);
    put_s(&l, "NATBENCH 2/3 SH-2 CYCLES, SUM OF CALLS");
    l = line(1, row++);
    put_s(&l, "RTN    C       COLD       WARM");
    for (unsigned k = 0; k <= NB_ROUTINES; k++) {
        for (unsigned c = 0; c < CANDIDATES; c++) {
            l = line(1, row++);
            if (c == 0u) {
                put_name(&l, k);
            } else {
                put_s(&l, "      ");
            }
            put_s(&l, " ");
            l.s[l.n++] = k_cand_name[c];
            put_u(&l, g[k].cold[c], 11, false);
            put_u(&l, g[k].warm[c], 11, false);
        }
    }

    /* Screen 3: SH-2 cycles per 68000 instruction, and T/N. */
    row = 0;
    l = line(2, row++);
    put_s(&l, "NATBENCH 3/3 SH-2 CYCLES PER 68K INSN");
    l = line(2, row++);
    put_s(&l, "RTN     T      N      L      I");
    for (unsigned k = 0; k <= NB_ROUTINES; k++) {
        for (unsigned w = 0; w < 2u; w++) {
            l = line(2, row++);
            if (w == 0u) {
                put_name(&l, k);
            } else {
                put_s(&l, "      ");
            }
            put_s(&l, w == 0u ? "C" : "W");
            for (unsigned c = 0; c < CANDIDATES; c++) {
                put_u(&l, per10(w == 0u ? g[k].cold[c] : g[k].warm[c], g[k].insns), 7, true);
            }
        }
        l = line(2, row++);
        put_s(&l, "  T/N COLD");
        put_u(&l, per10(g[k].cold[C_T], g[k].cold[C_N]), 6, true);
        put_s(&l, " WARM");
        put_u(&l, per10(g[k].warm[C_T], g[k].warm[C_N]), 6, true);
        put_s(&l, " I/N W");
        put_u(&l, per10(g[k].warm[C_I], g[k].warm[C_N]), 6, true);
    }
}

/* --- setup ---------------------------------------------------------------- */

static const char *g_error;

static uint32_t load_calls(void) {
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "CALLS.BIN") != 0) {
            continue;
        }
        if (entry->size == 0u || entry->size > NB_MAX_FILE) {
            return 0u;
        }
        if (cd_block_sectors_read(entry->starting_fad, g_file, entry->size) != 0) {
            return 0u;
        }
        return (uint32_t)entry->size;
    }
    return 0u;
}

/*
 * Where the cartridge pages go (natbench_format.h): High work RAM offset
 * (g_shift + address - g_lo) mod 1 MiB, read at HIGH_WRAM + g_shift +
 * (address - g_lo), up to 3 MiB in, through the mirrors. Every page must
 * land between the program's end plus a margin for the heap and the last
 * 4 KiB (the heap's end marker); the first shift that fits is used.
 */
extern uint8_t end[]; /* the linker's _end: the end of .bss */

static bool place_pages(const uint8_t *page, uint32_t pages) {
    const uint32_t floor = (((uint32_t)(uintptr_t)end - HIGH_WRAM) + HEAP_MARGIN + 0xFFFu) & ~0xFFFu;
    const uint32_t ceiling = NB_HIGH_WRAM_SIZE - NB_PAGE_SIZE;
    for (uint32_t shift = 0; shift < NB_HIGH_WRAM_SIZE; shift += NB_PAGE_SIZE) {
        bool fits = true;
        const uint8_t *p = page;
        for (uint32_t k = 0; fits && k < pages; k++, p += 4u + NB_PAGE_SIZE) {
            const uint32_t at = (shift + be32(p) - g_lo) % NB_HIGH_WRAM_SIZE;
            fits = at >= floor && at < ceiling;
        }
        if (fits) {
            g_shift = shift;
            return true;
        }
    }
    return false;
}

/* High work RAM's 1 MiB answers again 1 MiB and 2 MiB above itself. */
static bool high_wram_mirrored(uint32_t offset) {
    volatile uint32_t *a = (volatile uint32_t *)CT(HIGH_WRAM + offset);
    for (uint32_t m = 1; m <= 2u; m++) {
        volatile uint32_t *b = (volatile uint32_t *)CT(HIGH_WRAM + m * NB_HIGH_WRAM_SIZE + offset);
        *a = 0x5AA51234u + m;
        if (*b != 0x5AA51234u + m) return false;
        *b = 0x0F0FC3C3u + m;
        if (*a != 0x0F0FC3C3u + m) return false;
    }
    return true;
}

static bool setup(void) {
    const uint32_t size = load_calls();
    if (size == 0u) {
        g_error = "CALLS.BIN MISSING OR TOO LARGE";
        return false;
    }
    if (be32(g_file + 4u * NB_H_MAGIC) != NB_MAGIC || be32(g_file + 4u * NB_H_VERSION) != NB_VERSION ||
        be32(g_file + 4u * NB_H_FILE_SIZE) != size) {
        g_error = "CALLS.BIN: WRONG MAGIC/VERSION/SIZE";
        return false;
    }
    if (m68k_aot_timing != (uint8_t)MDRT_TIMING) {
        g_error = "TRANSLATED CODE FOR ANOTHER TIMING";
        return false;
    }
    g_frame = be32(g_file + 4u * NB_H_FRAME);
    g_calls = be32(g_file + 4u * NB_H_CALL_COUNT);
    g_lo = be32(g_file + 4u * NB_H_WIN_LO);
    g_hi = be32(g_file + 4u * NB_H_WIN_HI);
    const uint32_t pages = be32(g_file + 4u * NB_H_PAGE_COUNT);
    const uint8_t *const first_page = g_file + be32(g_file + 4u * NB_H_PAGES_OFF);
    g_base = g_file + be32(g_file + 4u * NB_H_BASE_OFF);
    g_calls_rec = g_file + be32(g_file + 4u * NB_H_CALLS_OFF);
    g_diffs = g_file + be32(g_file + 4u * NB_H_DIFFS_OFF);
    if (g_calls == 0u || g_calls > MAX_CALLS || g_hi - g_lo > NB_MIRROR_SPAN || pages == 0u) {
        g_error = "CALLS.BIN: TOO MANY CALLS OR WIDE";
        return false;
    }
    if (!place_pages(first_page, pages)) {
        g_error = "NO ROOM FOR THE PAGES IN HIGH WRAM";
        return false;
    }
    if (!high_wram_mirrored((g_shift + be32(first_page) - g_lo) % NB_HIGH_WRAM_SIZE)) {
        g_error = "HIGH WORK RAM NOT MIRRORED";
        return false;
    }
    const uint8_t *page = first_page;
    for (uint32_t k = 0; k < pages; k++, page += 4u + NB_PAGE_SIZE) {
        uint8_t *dst = (uint8_t *)CT(HIGH_WRAM + g_shift + (be32(page) - g_lo));
        memcpy(dst, page + 4u, NB_PAGE_SIZE);
    }
    /* Each page must read back through the base, as the code reads it. */
    page = first_page;
    for (uint32_t k = 0; k < pages; k++, page += 4u + NB_PAGE_SIZE) {
        const uint8_t *at = (const uint8_t *)CT(HIGH_WRAM + g_shift + (be32(page) - g_lo));
        if (memcmp(at, page + 4u, NB_PAGE_SIZE) != 0) {
            g_error = "CARTRIDGE PAGES OVERLAP IN HIGH WRAM";
            return false;
        }
    }
    cpu_cache_purge();
    return true;
}

static void on_vblank_out(void *context) {
    (void)context;
    g_vblanks++;
    smpc_peripheral_intback_issue();
}

void
user_init(void)
{
    cd_block_init();
    smpc_peripheral_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_8);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
    vdp2_tvmd_display_clear();
}

int
main(void)
{
    const bool ok = setup();
    if (ok) {
        /*
         * As EXP-0035's rows: sound CPU and slave SH-2 off, VDP1 idle and
         * the display off while measuring, interrupts masked.
         */
        (void)smpc_smc_sndoff_call();
        (void)smpc_smc_sshoff_call();
        vdp1_env_stop();
        for (unsigned i = 0; i < 2u; i++) {
            vdp2_sync();
            vdp2_sync_wait();
        }
        const uint8_t mask = cpu_intc_mask_get();
        cpu_intc_mask_set(15);
        measure();
        cpu_intc_mask_set(mask);
        vdp1_env_default_set();
        format();
    }

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
    vdp2_tvmd_display_set();

    unsigned screen = 0;
    uint32_t switch_at = g_vblanks + SWITCH_VBLANKS;
    uint16_t previous = 0;
    for (;;) {
        smpc_peripheral_process();
        smpc_peripheral_digital_t pad = { 0 };
        smpc_peripheral_digital_port(1, &pad);
        const uint16_t down = pad.connected ? (pad.pressed.raw & PERIPHERAL_DIGITAL_ALL) : 0;
        if ((down & ~previous) != 0 || (int32_t)(g_vblanks - switch_at) >= 0) {
            screen = (screen + 1u) % 3u;
            switch_at = g_vblanks + SWITCH_VBLANKS;
        }
        previous = down;

        dbgio_puts("\x1B[H\x1B[2J");
        if (!ok) {
            dbgio_puts("NATBENCH EXP-0044\n\nERROR: ");
            dbgio_puts(g_error);
            dbgio_puts("\n");
        } else {
            for (unsigned i = 0; i + 1u < LINES; i++) {
                dbgio_puts(g_lines[screen][i]);
                dbgio_puts("\n");
            }
        }
        dbgio_flush();
        vdp2_sync();
        vdp2_sync_wait();
    }
}
