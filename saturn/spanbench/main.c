/*
 * SPANBENCH (M4.2b): the two prices of SoR3's data in Low WRAM. The setup is
 * that of the M4.2 card in docs/agent_execution_plan.md, "Speed":
 *   S  one longest search with a cold list and warm code: SEARCH COLD
 *   L  one cold line of Low WRAM less one of High WRAM: 4 x (RD LO SEQ - RD HI SEQ)
 * SEARCH WARM is SEARCH COLD without the purges; it must be faster, or the
 * purge did nothing. The harness, the empty runs and the machine's state are
 * those of saturn/hwcost, whose rows.c is built in unchanged.
 */
#include <yaul.h>

#include "rows.h"
#include "sor3_data.h"

enum {
    LOW_DATA = 0x00230000,
    DATA_BYTES = 0x10000,
    SEQ_CHUNK_BYTES = 0x4000,
    SEQ_LINES = DATA_BYTES / 16,
    LINE_CAP = 41,
};

typedef const uint8_t *(*lookup_t)(uint32_t addr, uint32_t len);

/* Called through a volatile pointer: link-time optimization otherwise copies Yaul's
 * function into the loop, where it no longer runs uncached. */
static void (*const volatile k_purge)(void *address, uint32_t len) = cpu_cache_area_purge;

/* A start that needs the most steps, and the entries that its search halves. */
typedef struct {
    uint32_t address;
    const sor3_span_t *first;
    uint32_t bytes; /* 15 more than they take */
} target_t;

/* The list and the targets, made by tools/saturn/spanbench.py for each build. */
#include "spans.h"

/* Work RAM for the lookup, and what RD HI SEQ reads. */
uint8_t g_wram[DATA_BYTES] __aligned(64);
static uint32_t s_missing;

/* noipa: a function of its own, as the game's stop or late read will be. */
__attribute__((noipa)) const uint8_t *
sor3_data_missing(uint32_t addr __unused, uint32_t len __unused)
{
    s_missing++;
    return NULL;
}

/* The targets are read past the cache, so that they push nothing out of it.
 * noipa keeps one loop for the lookup and for the function that returns at once. */
static __attribute__((noipa)) void
search_cold(lookup_t lookup, uint32_t n)
{
    const target_t *t = (const target_t *)((uintptr_t)k_targets | CPU_CACHE_THROUGH);
    for (; n != 0u; n--, t++) {
        sor3_data_forget();
        k_purge((void *)(uintptr_t)t->first, t->bytes);
        (void)lookup(t->address, 1u);
    }
}

static __attribute__((noipa)) void
search_warm(lookup_t lookup, uint32_t n)
{
    const target_t *t = (const target_t *)((uintptr_t)k_targets | CPU_CACHE_THROUGH);
    for (; n != 0u; n--, t++) {
        sor3_data_forget();
        (void)lookup(t->address, 1u);
    }
}

static void run_cold(uintptr_t p __unused, uint32_t n) { search_cold(sor3_data, n); }
static void run_warm(uintptr_t p __unused, uint32_t n) { search_warm(sor3_data, n); }
static void run_cold_empty(uintptr_t p __unused, uint32_t n) { search_cold((lookup_t)(uintptr_t)hwcost_ret, n); }
static void run_warm_empty(uintptr_t p __unused, uint32_t n) { search_warm((lookup_t)(uintptr_t)hwcost_ret, n); }

#define SEARCH(label, fn, empty) { label, fn, empty, 0, 0, TARGETS, TARGETS, 1, 1, TARGETS, \
    HWCOST_CCR_NORMAL, true }
/* As in saturn/hwcost/main.c. */
#define SEQ(label, base) { label, hwcost_rd32, hwcost_skip, (uintptr_t)(base), SEQ_CHUNK_BYTES, \
    SEQ_CHUNK_BYTES / 64, SEQ_CHUNK_BYTES / 64, 1, DATA_BYTES / SEQ_CHUNK_BYTES, 16384, \
    HWCOST_CCR_NORMAL, false }

enum { CAL, COLD, WARM, HI, LO, ROWS };
static const hwcost_row_t k_rows[ROWS] = {
    [CAL] = { "CAL LOOP", hwcost_cal, hwcost_ret, 0, 0, 25000, 0, 1, 4, 100000, HWCOST_CCR_NORMAL, false },
    [COLD] = SEARCH("SEARCH COLD", run_cold, run_cold_empty),
    [WARM] = SEARCH("SEARCH WARM", run_warm, run_warm_empty),
    [HI] = SEQ("RD HI SEQ", g_wram),
    [LO] = SEQ("RD LO SEQ", LOW_DATA),
};

/* How many spans the lookup finds by their start, each by a search. */
static uint32_t
found(void)
{
    uint32_t good = 0u;
    for (uint32_t i = 0; i < SPANS; i++) {
        sor3_data_forget();
        good += sor3_data(k_spans[i].address, k_spans[i].size) == k_spans[i].where;
    }
    return good;
}

static void
put_line(const char *line)
{
    dbgio_puts("  ");
    dbgio_puts(line);
    dbgio_puts("\n");
}

void
user_init(void)
{
    cpu_frt_init(CPU_FRT_CLOCK_DIV_8);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
    vdp2_tvmd_display_clear();
}

int
main(void)
{
    /* The state of saturn/hwcost/main.c: sound CPU and slave off, VDP1 idle,
     * VDP2's display off from the second VBlank on. */
    const uint8_t sndoff = smpc_smc_sndoff_call();
    const uint8_t sshoff = smpc_smc_sshoff_call();
    vdp1_env_stop();
    for (unsigned i = 0; i < 2; i++) {
        vdp2_sync();
        vdp2_sync_wait();
    }

    sor3_data_open(k_spans, SPANS);

    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    const uint16_t tvmd = MEMORY_READ(16, VDP2(TVMD));
    const uint16_t edsr = MEMORY_READ(16, VDP1(EDSR));
    hwcost_result_t results[ROWS];
    for (unsigned i = 0; i < ROWS; i++) {
        hwcost_measure(&k_rows[i], &results[i]);
    }
    char state[LINE_CAP];
    hwcost_format_state(state, sizeof(state), tvmd, MEMORY_READ(16, VDP2(TVMD)), edsr,
        MEMORY_READ(16, VDP1(EDSR)), sndoff, sshoff);
    const uint32_t good = found();
    cpu_intc_mask_set(mask);
    vdp1_env_default_set();

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp2_tvmd_display_set();

    char line[LINE_CAP];
    dbgio_puts("\x1B[H\x1B[2J");
    dbgio_puts("  SOR3 SPAN SEARCH AND LOW WRAM M4.2B\n  LIST " SPANS_ID "\n");
    put_line(state);
    dbgio_puts("\n  SH-2 CYCLES PER UNIT\n");
    for (unsigned i = 0; i < ROWS; i++) {
        hwcost_format(line, sizeof(line), k_rows[i].label,
            hwcost_cycles_x100(results[i].ticks, k_rows[i].units, results[i].overhead_ticks,
                results[i].overflowed));
        put_line(line);
    }
    dbgio_puts("\n");
    hwcost_format(line, sizeof(line), "S",
        hwcost_cycles_x100(results[COLD].ticks, TARGETS, results[COLD].overhead_ticks,
            results[COLD].overflowed));
    put_line(line);
    hwcost_format(line, sizeof(line), "L",
        hwcost_cycles_x100(results[LO].ticks - results[LO].overhead_ticks, SEQ_LINES,
            results[HI].ticks - results[HI].overhead_ticks,
            results[LO].overflowed || results[HI].overflowed));
    put_line(line);
    dbgio_puts("\n  FRT/8 TICKS: ROW, EMPTY, MAX CHUNK\n");
    for (unsigned i = 0; i < ROWS; i++) {
        hwcost_format_raw(line, sizeof(line), k_rows[i].label, results[i].ticks,
            results[i].overhead_ticks, results[i].max_chunk_ticks);
        put_line(line);
    }
    dbgio_puts("\n  SPANS, FOUND, NOT FOUND; TARGETS\n");
    hwcost_format_raw(line, sizeof(line), "LIST", SPANS, good, s_missing);
    put_line(line);
    hwcost_format_raw(line, sizeof(line), "SEARCHED", TARGETS, STEPS, 0u);
    put_line(line);
    dbgio_flush();
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}
