/*
 * LIFTBENCH (M2.2b): SH-2 time of the lifted SoR2 routines (src/sor2/game,
 * built as SOR2.BIN builds them) on the calls of one route frame (LIFT.BIN,
 * liftbench.h, from tools/host_ref/mdrt/liftbench_pack.c). No 68000 code,
 * no interpreter, no translator: the program links only the lifted C, the
 * SPAK reader and the game's memory regions.
 *
 * LIFT.BIN is read into Low work RAM and CORE_US.PAK into g_core_pak (the
 * cartridge data the routines read through sor2_data). For every call the program restores work RAM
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
 * work RAM checksum and the returned values against LIFT.BIN (the host's
 * lifted result, which equals the 68000 interpreter's), no read outside
 * CORE_US.PAK and no timer overflow.
 *
 * With DRAW.BIN on the disc (tools/host_ref/mdrt/drawbench_capture.c),
 * the renderer subset (src/sor2/render) is timed the same way, cold and
 * warm: the frame's sprite table to VDP1 commands, its line scroll table
 * in mode 3 (a value a line, the costliest mode, whatever mode the frame
 * used) and a CPU copy of the route's most DMA bytes in a frame from the
 * pack to VDP1 VRAM, standing for the art uploads (D-091).
 *
 * One screen of results: per entry its calls, the 68000 cycles on the
 * Genesis (the reference's figures in LIFT.BIN) and the SH-2 cycles cold
 * and warm, then the frame's totals as a share of one frame
 * (3,507 FRT/128 ticks, 448,896 cycles; master plan §3).
 */
#include <yaul.h>

#include <string.h>

#include "liftbench.h"
#include "sor2_draw.h"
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
    ENTRIES = 16, /* listed on screen, in order of first call; more count in ALL only */
    DRAW_SIZE = 40 + 640 + 1024, /* DRAW.BIN */
    DRAW_CMDS = 2 + 200,
    VDP1_ART = 0x25C10000, /* a VDP1 VRAM area the bench may overwrite */
};


static uint32_t k_entries[ENTRIES];
static unsigned g_entry_count;

static uint8_t *const g_file = (uint8_t *)LOW_WRAM; /* LIFT.BIN */
static uint32_t g_calls;
static lb_result_t g_result;
static uint32_t g_regs[LB_MAX_CALLS][16]; /* A0-A7, D0-D7 */
static uint32_t g_pc[LB_MAX_CALLS];
static uint32_t g_cold[LB_MAX_CALLS];
static uint32_t g_warm[LB_MAX_CALLS];
static uint32_t g_empty_sum;
static uint32_t g_bad_call; /* first failing call + 1 */
static uint32_t g_bad_count;
static uint32_t g_overflows;
static volatile uint32_t g_faults;
static char g_lines[LINES][LINE_CAP];

/* The renderer subset (DRAW.BIN). */
static uint8_t g_draw[2048] __attribute__((aligned(4))); /* one sector */
static bool g_draw_on;
static bool g_h40;
static uint32_t g_art_bytes;
static uint16_t g_cmd_end;
static sor2_sprite_words_t g_words;
static sor2_cmd_word_t g_cmds[DRAW_CMDS][8];
static int32_t g_ls_a[224], g_ls_b[224];
typedef struct { uint32_t cold, warm; } cost_t; /* FRT ticks: one run cold, WARM_RUNS runs warm */
static cost_t g_draw_cost, g_scroll_cost, g_art_cost;
static const char *g_error;

/* The sound request (sor2_game.h): counted only; the bench plays nothing. */
static uint32_t g_sound_requests;
void sor2_sound_request(uint16_t request) {
    (void)request;
    g_sound_requests++;
}

/* The driver's per-frame entries (sor2_game.h): counted with the requests. */
void sor2_sound_driver(uint32_t entry) {
    (void)entry;
    g_sound_requests++;
}

/* The frame wait (sor2_game.h): counted only; the bench does not wait. */
static uint32_t g_vblank_waits;
void sor2_wait_vblank(void) { g_vblank_waits++; }

/* Code outside the slice (sor2_game.h): counted; no bench case reaches it. */
static uint32_t g_outside;
void sor2_outside_slice(uint32_t pc) {
    (void)pc;
    g_outside++;
}

/* Device reads (sor2_game.h): counted; the bench's console has no pad
 * pressed, the bus granted and the VDP idle. */
static uint32_t g_dev_reads;
uint32_t sor2_dev_read(uint32_t addr, uint8_t size) {
    (void)addr;
    (void)size;
    g_dev_reads++;
    return 0u;
}

/* Device writes (sor2_game.h): counted only; the bench draws nothing. */
static uint32_t g_dev_writes;
void sor2_dev_write(uint32_t addr, uint32_t value, uint8_t size) {
    (void)addr;
    (void)value;
    (void)size;
    g_dev_writes++;
}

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
    return lb_be32(g_file + hdr(LB_H_CALLS_OFF) + 4u * (call * LB_CALL_WORDS + w));
}

/* Work RAM at the call's entry, read through the cache-through mirror. */
static void restore_wram(uint32_t call) {
    const uint32_t *src = (const uint32_t *)CT(g_file + hdr(LB_H_BASE_OFF));
    uint32_t *dst = (uint32_t *)(void *)g_wram;
    for (uint32_t i = 0; i < 0x10000u / 4u; i++) {
        dst[i] = src[i];
    }
    const uint8_t *d = (const uint8_t *)CT(g_file + hdr(LB_H_DIFFS_OFF) + rec(call, LB_C_DIFF_OFF));
    const uint8_t *end = d + rec(call, LB_C_DIFF_BYTES);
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
    (void)lift_call(pc, a, a + 8, &g_result);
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
    return lb_checksum((const uint8_t *)CT(g_wram)) == rec(call, LB_C_CHECKSUM) &&
           g_result == rec(call, LB_C_RESULT) && g_faults == faults_before;
}

static void __attribute__((noinline)) draw_run(void) {
    g_cmd_end = sor2_draw_sprites(&g_words, g_h40, 0x0400u, g_cmds, 2u, DRAW_CMDS);
}

static void __attribute__((noinline)) scroll_run(void) {
    sor2_draw_line_scroll(3u, 0x1FFu, g_ls_a, g_ls_b);
}

static void __attribute__((noinline)) art_run(void) {
    const uint32_t *src = (const uint32_t *)(const void *)g_core_pak;
    volatile uint32_t *dst = (volatile uint32_t *)VDP1_ART;
    for (uint32_t i = 0; i < g_art_bytes / 4u; i++) dst[i] = src[i];
}

static uint16_t timed_fn(void (*fn)(void), bool *ovf) {
    cpu_frt_count_set(0);
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~(FTCSR_OVF | FTCSR_CCLRA));
    fn();
    const uint16_t ticks = cpu_frt_count_get();
    *ovf |= (MEMORY_READ(8, CPU(FTCSR)) & FTCSR_OVF) != 0u;
    return ticks;
}

static cost_t measure_fn(void (*fn)(void)) {
    bool ovf = false;
    cost_t c = { 0u, 0u };
    cpu_cache_purge();
    c.cold = timed_fn(fn, &ovf);
    for (unsigned k = 0; k < WARM_RUNS; k++) c.warm += timed_fn(fn, &ovf);
    g_overflows += ovf;
    return c;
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
    if (g_draw_on) {
        g_draw_cost = measure_fn(draw_run);
        g_scroll_cost = measure_fn(scroll_run);
        g_art_cost = measure_fn(art_run);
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
        for (unsigned k = 0; k < g_entry_count; k++) {
            if (k_entries[k] == g_pc[call]) e = k;
        }
        const uint32_t cold = g_cold[call] > empty_cold ? (g_cold[call] - empty_cold) * 8u : 0u;
        const uint32_t warm_sum = g_warm[call] > g_empty_sum ? g_warm[call] - g_empty_sum : 0u;
        const uint32_t warm = (warm_sum * 8u + WARM_RUNS / 2u) / WARM_RUNS;
        for (unsigned k = 0; k < 2u; k++) {
            const unsigned at = k == 0u ? e : ENTRIES;
            if (k == 0u && e == ENTRIES) continue;
            g[at].calls++;
            g[at].c68 += rec(call, LB_C_REF_CYCLES);
            g[at].cold += cold;
            g[at].warm += warm;
        }
    }
    line_t l = next_line();
    put_s(&l, "LIFTBENCH M2.2B FRAME ");
    put_u(&l, hdr(LB_H_FRAME), 0, false);
    put_s(&l, ", SH-2 CYC");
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
    if (g_draw_on) {
        static const char *const k_names[3] = { "DRAW ", "SCROLL ", "ART " };
        const cost_t *const k_costs[3] = { &g_draw_cost, &g_scroll_cost, &g_art_cost };
        const uint32_t k_counts[3] = { (uint32_t)(g_cmd_end - 2u), 224u, g_art_bytes };
        uint32_t cold_sum = 0u, warm_sum = 0u;
        for (unsigned k = 0; k < 3u; k++) {
            const uint32_t cold = k_costs[k]->cold > empty_cold ? (k_costs[k]->cold - empty_cold) * 8u : 0u;
            const uint32_t ws = k_costs[k]->warm > g_empty_sum ? k_costs[k]->warm - g_empty_sum : 0u;
            const uint32_t warm = (ws * 8u + WARM_RUNS / 2u) / WARM_RUNS;
            cold_sum += cold;
            warm_sum += warm;
            l = next_line();
            put_s(&l, k_names[k]);
            put_u(&l, k_counts[k], 0, false);
            put_s(&l, " C ");
            put_u(&l, cold, 0, false);
            put_s(&l, " W ");
            put_u(&l, warm, 0, false);
        }
        l = next_line();
        put_s(&l, "RENDER COLD ");
        put_u(&l, frame_per_mille(cold_sum), 0, true);
        put_s(&l, "% WARM ");
        put_u(&l, frame_per_mille(warm_sum), 0, true);
        put_s(&l, "%");
    }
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
    uint32_t size = 0u, pak_size = 0u;
    stage("READING THE ROOT DIRECTORY");
    if (!sat_pak_init()) {
        g_error = "NO ROOT DIRECTORY";
        return false;
    }
    stage("LOADING LIFT.BIN");
    if (!load("LIFT.BIN", g_file, LB_MAX_FILE, &size)) {
        g_error = "LIFT.BIN MISSING OR TOO LARGE";
        return false;
    }
    if (hdr(LB_H_MAGIC) != LB_MAGIC || hdr(LB_H_FILE_SIZE) != size) {
        g_error = "LIFT.BIN: WRONG MAGIC OR SIZE";
        return false;
    }
    g_calls = hdr(LB_H_CALL_COUNT);
    if (g_calls == 0u || g_calls > LB_MAX_CALLS) {
        g_error = "LIFT.BIN: TOO MANY CALLS";
        return false;
    }
    stage("LOADING CORE_US.PAK");
    if (!load("CORE_US.PAK", g_core_pak, SOR_GAME_CORE_PAK_SIZE, &pak_size) ||
        sor2_open_core(g_core_pak, pak_size) != SAT_SPAK_OK) {
        g_error = "CORE_US.PAK MISSING OR BAD";
        return false;
    }
    uint32_t draw_size = 0u;
    if (load("DRAW.BIN", g_draw, sizeof g_draw, &draw_size)) {
        if (draw_size != DRAW_SIZE || lb_be32(g_draw) != 0x44524157u) {
            g_error = "DRAW.BIN: WRONG MAGIC OR SIZE";
            return false;
        }
        g_draw_on = true;
        g_h40 = lb_be32(g_draw + 8u) != 0u;
        g_art_bytes = (lb_be32(g_draw + 24u) + 3u) & ~3u;
        for (unsigned i = 0; i < 320u; i++) {
            sor2_tables.sat[i] = (uint16_t)((g_draw[40u + 2u * i] << 8) | g_draw[41u + 2u * i]);
        }
        for (unsigned i = 0; i < 512u; i++) {
            sor2_tables.hscroll[i] = (uint16_t)((g_draw[680u + 2u * i] << 8) | g_draw[681u + 2u * i]);
        }
    }
    for (uint32_t call = 0; call < g_calls; call++) {
        g_pc[call] = rec(call, LB_C_PC) & 0x00FFFFFFu;
        for (unsigned k = 0; k < 8u; k++) g_regs[call][k] = rec(call, LB_C_A + k);
        for (unsigned k = 0; k < 8u; k++) g_regs[call][8u + k] = rec(call, LB_C_D + k);
        unsigned e = 0;
        while (e < g_entry_count && k_entries[e] != g_pc[call]) e++;
        if (e == g_entry_count && g_entry_count < ENTRIES) k_entries[g_entry_count++] = g_pc[call];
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
