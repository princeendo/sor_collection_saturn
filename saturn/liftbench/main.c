/*
 * LIFTBENCH (M2.2b): SH-2 time of the lifted SoR2 routines (src/sor2/game,
 * built as SOR2.BIN builds them) on the calls of one route frame
 * (CALLS.BIN from tools/host_ref/mdrt/natbench_capture.c and
 * natbench_pack.c; saturn/natbench/natbench_format.h). No 68000 code, no
 * interpreter, no translator: the program links only the lifted C, the SPAK
 * reader and the game's memory regions.
 *
 * CALLS.BIN is read into Low work RAM, CORE_US.PAK into g_core_pak (the
 * cartridge data the routines read through sor2_data), EXPECT.BIN
 * (liftbench.h) into .bss. For every call the program restores work RAM
 * (base, then the call's diffs; untimed), runs lift_call and times it with
 * the free-running timer at clock/8 (one tick is 8 SH-2 cycles), as
 * EXP-0044's natbench does:
 *   cold  the cache purged (cpu_cache_purge) just before the run
 *   warm  the sum of 16 runs that follow it, each restored first; the
 *         restore reads its sources through the cache-through mirror
 * The empty timed region (lift_call of an entry not lifted) is measured
 * the same way and subtracted. Interrupts are masked, the sound CPU and
 * the slave SH-2 are off and VDP1 is idle while measuring.
 *
 * Self-check after the cold run and the last warm run of every call: the
 * work RAM checksum against EXPECT.BIN (the host's lifted result, which
 * equals the 68000 interpreter's), no read outside CORE_US.PAK and no
 * timer overflow.
 *
 * One screen of results: per entry its calls, the 68000 cycles on the
 * Genesis (the reference's figures in CALLS.BIN) and the SH-2 cycles cold
 * and warm, then the frame's totals as a share of one frame
 * (3,507 FRT/128 ticks, 448,896 cycles; master plan §3).
 */
#include <yaul.h>

#include <string.h>

#include "liftbench.h"
#include "natbench_format.h"
#include "sat_pak.h"
#include "sor_game_mem.h"

#define CT(address) ((uintptr_t)(address) | CPU_CACHE_THROUGH)

enum {
    LOW_WRAM = 0x00200000,
    WARM_RUNS = 16,
    LINES = 28,
    LINE_CAP = 41,
    FTCSR_OVF = 0x02,
    FTCSR_CCLRA = 0x01,
    FRAME_CYCLES = 3507 * 128,
    ENTRIES = 6,
};

extern sat_spak_t g_sor2_core;

static const uint32_t k_entries[ENTRIES] = {
    0x020D0Eu, 0x020DF4u, 0x021DD8u, 0x021E98u, 0x021F6Au, 0x010F0Cu,
};

static uint8_t *const g_file = (uint8_t *)LOW_WRAM; /* CALLS.BIN */
static uint8_t g_expect[4u * (2u + LB_MAX_CALLS) + 2048u] __aligned(16);
static uint32_t g_calls;
static uint32_t g_regs[LB_MAX_CALLS][8];
static uint32_t g_pc[LB_MAX_CALLS];
static uint32_t g_cold[LB_MAX_CALLS];
static uint32_t g_warm[LB_MAX_CALLS];
static uint32_t g_empty_sum;
static uint32_t g_bad_call; /* first failing call + 1 */
static uint32_t g_bad_count;
static uint32_t g_overflows;
static volatile uint32_t g_faults;
static char g_lines[LINES][LINE_CAP];
static const char *g_error;

/* A read no pack holds: counted (the self-check fails); the caller gets
 * readable bytes (the pack buffer) so that the run ends. */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len) {
    (void)addr;
    (void)len;
    g_faults++;
    return g_core_pak;
}

static uint32_t hdr(uint32_t w) { return lb_be32(g_file + 4u * w); }
static uint32_t rec(uint32_t call, uint32_t w) {
    return lb_be32(g_file + hdr(NB_H_CALLS_OFF) + 4u * (call * NB_CALL_WORDS + w));
}

/* Work RAM at the call's entry, read through the cache-through mirror. */
static void restore_wram(uint32_t call) {
    const uint32_t *src = (const uint32_t *)CT(g_file + hdr(NB_H_BASE_OFF));
    uint32_t *dst = (uint32_t *)(void *)g_wram;
    for (uint32_t i = 0; i < 0x10000u / 4u; i++) {
        dst[i] = src[i];
    }
    const uint8_t *d = (const uint8_t *)CT(g_file + hdr(NB_H_DIFFS_OFF) + rec(call, NB_C_DIFF_OFF));
    const uint8_t *end = d + rec(call, NB_C_DIFF_BYTES);
    while (d < end) {
        const uint32_t head = lb_be32(d);
        const uint32_t off = head >> 16;
        const uint32_t len = head & 0xFFFFu;
        for (uint32_t i = 0; i < len; i++) {
            g_wram[off + i] = d[4u + i];
        }
        d += 4u + ((len + 3u) & ~3u);
    }
}

static void __attribute__((noinline)) run(uint32_t pc, const uint32_t *a) {
    (void)lift_call(pc, a);
}

static uint16_t timed(uint32_t pc, const uint32_t *a, bool *ovf) {
    cpu_frt_count_set(0);
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~(FTCSR_OVF | FTCSR_CCLRA));
    run(pc, a);
    const uint16_t ticks = cpu_frt_count_get();
    *ovf |= (MEMORY_READ(8, CPU(FTCSR)) & FTCSR_OVF) != 0u;
    return ticks;
}

static bool checked(uint32_t call, uint32_t faults_before) {
    const uint32_t want = lb_be32(g_expect + 4u * (2u + call));
    return lb_checksum((const uint8_t *)CT(g_wram)) == want && g_faults == faults_before;
}

static void measure(void) {
    static const uint32_t k_none[8];
    for (unsigned i = 0; i <= WARM_RUNS; i++) {
        bool ovf = false;
        const uint16_t ticks = timed(0u, k_none, &ovf);
        if (i > 0u) g_empty_sum += ticks;
    }
    for (uint32_t call = 0; call < g_calls; call++) {
        bool ovf = false;
        restore_wram(call);
        uint32_t faults = g_faults;
        cpu_cache_purge();
        g_cold[call] = timed(g_pc[call], g_regs[call], &ovf);
        bool ok = checked(call, faults);
        uint32_t sum = 0u;
        for (unsigned k = 0; k < WARM_RUNS; k++) {
            restore_wram(call);
            faults = g_faults;
            sum += timed(g_pc[call], g_regs[call], &ovf);
        }
        g_warm[call] = sum;
        ok = ok && checked(call, faults);
        g_overflows += ovf;
        if (!ok) {
            g_bad_count++;
            if (g_bad_call == 0u) g_bad_call = call + 1u;
        }
    }
}

/* --- text (natbench's helpers) ------------------------------------------- */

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

static unsigned g_row;
static line_t next_line(void) {
    line_t l = { g_lines[g_row < LINES - 1u ? g_row : LINES - 1u], 0u };
    l.s[0] = '\0';
    if (g_row < LINES - 1u) g_row++;
    return l;
}

/* Tenths of a percent of one frame. */
static uint32_t frame_per_mille(uint32_t cycles) {
    return (uint32_t)(((uint64_t)cycles * 1000u + FRAME_CYCLES / 2u) / FRAME_CYCLES);
}

static void format(void) {
    const uint32_t empty_warm = (g_empty_sum + WARM_RUNS / 2u) / WARM_RUNS;
    const uint32_t empty_cold = empty_warm; /* the empty region is tiny */
    struct { uint32_t calls, c68, cold, warm; } g[ENTRIES + 1];
    memset(g, 0, sizeof g);
    for (uint32_t call = 0; call < g_calls; call++) {
        unsigned e = ENTRIES;
        for (unsigned k = 0; k < ENTRIES; k++) {
            if (k_entries[k] == g_pc[call]) e = k;
        }
        const uint32_t cold = g_cold[call] > empty_cold ? (g_cold[call] - empty_cold) * 8u : 0u;
        const uint32_t warm_sum = g_warm[call] > g_empty_sum ? g_warm[call] - g_empty_sum : 0u;
        const uint32_t warm = (warm_sum * 8u + WARM_RUNS / 2u) / WARM_RUNS;
        for (unsigned k = 0; k < 2u; k++) {
            const unsigned at = k == 0u ? e : ENTRIES;
            if (k == 0u && e == ENTRIES) continue;
            g[at].calls++;
            g[at].c68 += rec(call, NB_C_REF_CYCLES);
            g[at].cold += cold;
            g[at].warm += warm;
        }
    }
    line_t l = next_line();
    put_s(&l, "LIFTBENCH M2.2B FRAME ");
    put_u(&l, hdr(NB_H_FRAME), 0, false);
    l = next_line();
    put_s(&l, "LIFTED C, SH-2 CYCLES (FRT/8 X 8)");
    l = next_line();
    l = next_line();
    put_s(&l, "ENTRY  CALLS  68K CYC   COLD   WARM");
    for (unsigned k = 0; k <= ENTRIES; k++) {
        if (k < ENTRIES && g[k].calls == 0u) continue;
        l = next_line();
        if (k < ENTRIES) {
            put_hex(&l, k_entries[k], 6);
        } else {
            put_s(&l, "ALL   ");
        }
        put_u(&l, g[k].calls, 6, false);
        put_u(&l, g[k].c68, 9, false);
        put_u(&l, g[k].cold, 7, false);
        put_u(&l, g[k].warm, 7, false);
    }
    l = next_line();
    l = next_line();
    put_s(&l, "FRAME 448896 CYC; COLD ");
    put_u(&l, frame_per_mille(g[ENTRIES].cold), 0, true);
    put_s(&l, "% WARM ");
    put_u(&l, frame_per_mille(g[ENTRIES].warm), 0, true);
    put_s(&l, "%");
    l = next_line();
    put_s(&l, "EMPTY REGION ");
    put_u(&l, empty_warm, 0, false);
    put_s(&l, " TICKS");
    l = next_line();
    l = next_line();
    put_s(&l, "CHECK: ");
    if (g_bad_count == 0u && g_overflows == 0u && g_faults == 0u) {
        put_s(&l, "PASS ");
        put_u(&l, g_calls, 0, false);
        put_s(&l, " CALLS");
    } else {
        put_s(&l, "FAIL ");
        put_u(&l, g_bad_count, 0, false);
        put_s(&l, " BAD, FIRST ");
        put_u(&l, g_bad_call, 0, false);
        l = next_line();
        put_s(&l, "OVERFLOWS ");
        put_u(&l, g_overflows, 0, false);
        put_s(&l, " FAULTS ");
        put_u(&l, g_faults, 0, false);
    }
}

/* --- setup ------------------------------------------------------------- */

/* The step under way, on screen before measuring starts: a still frame
 * shows where a stalled run stopped. */
static void stage(const char *what) {
    dbgio_puts("\x1B[H\x1B[2JLIFTBENCH M2.2B\n\n");
    dbgio_puts(what);
    dbgio_puts("\n");
    dbgio_flush();
    vdp2_sync();
    vdp2_sync_wait();
}

static bool load(const char *name, void *dst, uint32_t cap, uint32_t *size) {
    sat_pak_loc_t loc;
    if (!sat_pak_find(name, &loc) || loc.size == 0u || sat_pak_sector_round(loc.size) > cap) {
        return false;
    }
    *size = loc.size;
    return sat_pak_read(loc.fad, loc.size, dst);
}

static bool setup(void) {
    uint32_t size = 0u, expect_size = 0u, pak_size = 0u;
    stage("READING THE ROOT DIRECTORY");
    if (!sat_pak_init()) {
        g_error = "NO ROOT DIRECTORY";
        return false;
    }
    stage("LOADING CALLS.BIN");
    if (!load("CALLS.BIN", g_file, NB_MAX_FILE, &size)) {
        g_error = "CALLS.BIN MISSING OR TOO LARGE";
        return false;
    }
    if (hdr(NB_H_MAGIC) != NB_MAGIC || hdr(NB_H_VERSION) != NB_VERSION || hdr(NB_H_FILE_SIZE) != size) {
        g_error = "CALLS.BIN: WRONG MAGIC/VERSION/SIZE";
        return false;
    }
    g_calls = hdr(NB_H_CALL_COUNT);
    if (g_calls == 0u || g_calls > LB_MAX_CALLS) {
        g_error = "CALLS.BIN: TOO MANY CALLS";
        return false;
    }
    stage("LOADING EXPECT.BIN");
    if (!load("EXPECT.BIN", g_expect, sizeof g_expect, &expect_size) ||
        lb_be32(g_expect) != LB_MAGIC || lb_be32(g_expect + 4) != g_calls ||
        expect_size != 4u * (2u + g_calls)) {
        g_error = "EXPECT.BIN MISSING OR WRONG";
        return false;
    }
    stage("LOADING CORE_US.PAK");
    if (!load("CORE_US.PAK", g_core_pak, SOR_GAME_CORE_PAK_SIZE, &pak_size) ||
        sat_spak_open(&g_sor2_core, g_core_pak, pak_size) != SAT_SPAK_OK) {
        g_error = "CORE_US.PAK MISSING OR BAD";
        return false;
    }
    for (uint32_t call = 0; call < g_calls; call++) {
        g_pc[call] = rec(call, NB_C_PC) & 0x00FFFFFFu;
        for (unsigned k = 0; k < 8u; k++) g_regs[call][k] = rec(call, NB_C_A + k);
    }
    stage("MEASURING");
    cpu_cache_purge();
    return true;
}

void
user_init(void)
{
    cd_block_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_8);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
    vdp2_tvmd_display_clear();
}

int
main(void)
{
    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_tvmd_display_set();
    const bool ok = setup();
    if (ok) {
        /* As natbench (EXP-0044): sound CPU and slave SH-2 off, VDP1 idle
         * and the display off while measuring, interrupts masked. */
        stage("SNDOFF");
        (void)smpc_smc_sndoff_call();
        stage("SSHOFF");
        (void)smpc_smc_sshoff_call();
        stage("VDP1 STOP");
        vdp1_env_stop();
        stage("SYNC");
        for (unsigned i = 0; i < 2u; i++) {
            vdp2_sync();
            vdp2_sync_wait();
        }
        const uint8_t mask = cpu_intc_mask_get();
        stage("TIMING CALLS");
        cpu_intc_mask_set(15);
        measure();
        cpu_intc_mask_set(mask);
        stage("MEASURED");
        vdp1_env_default_set();
        stage("FORMATTING");
        format();
    }

    for (;;) {
        dbgio_puts("\x1B[H\x1B[2J");
        if (!ok) {
            dbgio_puts("LIFTBENCH M2.2B\n\nERROR: ");
            dbgio_puts(g_error);
            dbgio_puts("\n");
        } else {
            for (unsigned i = 0; i < g_row; i++) {
                dbgio_puts(g_lines[i]);
                dbgio_puts("\n");
            }
        }
        dbgio_flush();
        vdp2_sync();
        vdp2_sync_wait();
    }
}
