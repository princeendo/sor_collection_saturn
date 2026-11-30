/*
 * HW-DUAL (EXP-0082): what the slave SH-2 costs the master, idle and
 * working, and what a handoff costs, on the console. Built by
 * `HWCOST_SLAVE_MODES=2 saturn/hwcost/build.sh` from this file instead of
 * main.c (whose images, EXP-0035 and EXP-0074's HWCOST_SLAVE_MODES=1, are
 * unchanged). The row table and the row code (rows.c) are EXP-0035's.
 *
 * Every row runs once in each of seven slave states, in this order:
 *
 *  1. Yaul's idle loop as booted (the slave's cache off, polling FTCSR);
 *  2. the same loop with the slave's cache on (EXP-0081's modes B and C);
 *  3. the slave working in its cache: 4 adds a loop iteration, no bus;
 *  4. the slave reading High WRAM through the cache-through address, as
 *     fast as it can (the most bus traffic a slave makes);
 *  5. the slave storing 32-bit words to High WRAM, as fast as it can;
 *  6. the slave parked in SLEEP with its cache on (EXP-0055, EXP-0074);
 *  7. the slave stopped by SSHOFF.
 *
 * Between states 5 and 6 two more measurements run with the slave's cache
 * on and the master waiting on its own FRT input-capture flag (an on-chip
 * register, no bus):
 *
 *  - the slave runs the 24 rows itself (its FRT also counts /8), so its
 *    own costs can be compared with the master's;
 *  - the master times 1,024 handoffs: write a request word through the
 *    cache-through address, notify the slave (MINIT), wait until the slave
 *    has written the same word back (EXP-0081's empty job, without the
 *    cache purge).
 *
 * Screens 1-7 show the master's cycles per unit in each state, screen 8 the
 * slave's, screen 9 the state line, the slave's signature, the handoff
 * cost and how many loop iterations the working slave made in states 3-5.
 * Any pad 1 button advances; screens also advance every 5 seconds.
 */
#include <yaul.h>

#include <string.h>

#include "rows.h"

#define CT(address) ((uintptr_t)(address) | CPU_CACHE_THROUGH)
#define FN(address) ((hwcost_fn_t)(uintptr_t)(address))
#define CTW(var) (*(volatile uint32_t *)CT(&(var)))

enum {
    LOW_CODE = 0x00220000,
    LOW_DATA = 0x00230000,
    VDP2_STORES = 0x25E40000, /* VDP2 VRAM bank B0, 32 KiB */
    VDP1_STORES = 0x25C40000, /* VDP1 VRAM, 256 KiB past the command table */
    SOUND_STORES = 0x25A10000, /* sound RAM, 64 KiB in */
    DATA_BYTES = 0x10000,
    SEQ_CHUNK_BYTES = 0x4000,
    HOT_BYTES = 0x400,
    CODE_PASSES = 8,
    SWITCH_VBLANKS = 300,
    ROWS = 24,
    LINE_CAP = 40,
    SLAVE_BUF_BYTES = 0x4000,
    STATES = 7,
    SCREENS = STATES + 2,
    WAIT_POLLS = 4000000,
    TRIP_CHUNKS = 4,
    TRIPS_PER_CHUNK = 256,
};

static uint8_t data_hi[DATA_BYTES] __aligned(64);
static uint16_t code_hi[HWCOST_CODE_WORDS] __aligned(16);
static uint16_t code_mix[HWCOST_CODE_WORDS] __aligned(16);
static uint32_t mix_block[16] __aligned(64);
/* The working slave's buffer, apart from every row's data. */
static uint8_t slave_buf[SLAVE_BUF_BYTES] __aligned(64);

static const char *const k_state_name[STATES] = {
    "  MASTER, SLAVE IN YAUL IDLE LOOP\n",
    "  MASTER, SLAVE POLLING, CACHE ON\n",
    "  MASTER, SLAVE ADDS IN CACHE\n",
    "  MASTER, SLAVE READS HI WRAM CT\n",
    "  MASTER, SLAVE STORES TO HI WRAM\n",
    "  MASTER, SLAVE IN SLEEP, CACHE ON\n",
    "  MASTER, SLAVE OFF (SSHOFF)\n",
};
static char state_lines[STATES][ROWS][LINE_CAP];
static char slave_lines[ROWS][LINE_CAP];
static char info_lines[8][LINE_CAP];
static char state_line[LINE_CAP];

/* Shared words, each on its own cache line, used only through CTW(). */
static uint32_t s_sig __aligned(16);
static uint32_t s_stop __aligned(16);
static uint32_t s_running __aligned(16);
static uint32_t s_loops __aligned(16);
static uint32_t s_req __aligned(16);
static uint32_t s_ack __aligned(16);
/* What the slave's entry does on the next notify. */
enum { JOB_CACHE_ON, JOB_ADD, JOB_READ, JOB_STORE, JOB_ROWS, JOB_ACK, JOB_SLEEP };
static uint32_t s_job __aligned(16);
static hwcost_result_t s_slave_results[ROWS] __aligned(16);
static const hwcost_row_t *s_rows;

static volatile uint32_t vblanks;

#define END(code) ((uintptr_t)&(code)[HWCOST_CODE_INSNS])
#define LOW_END (LOW_CODE + 2u * HWCOST_CODE_INSNS)

/* The row macros of main.c (EXP-0035). */
#define SEQ(label, fn, base) { label, fn, hwcost_skip, (uintptr_t)(base), SEQ_CHUNK_BYTES, \
    SEQ_CHUNK_BYTES / 64, SEQ_CHUNK_BYTES / 64, 1, DATA_BYTES / SEQ_CHUNK_BYTES, 16384, \
    HWCOST_CCR_NORMAL, false }
#define HOT(label, fn, base) { label, fn, hwcost_skip, (uintptr_t)(base), 0, HOT_BYTES / 64, \
    HOT_BYTES / 64, 16, 4, 16384, HWCOST_CCR_NORMAL, true }
#define SEQ8(label, base) { label, hwcost_wr8, hwcost_skip, (uintptr_t)(base), 0x1000, 256, \
    256, 1, 16, 65536, HWCOST_CCR_NORMAL, false }
#define BUS16(label, base) { label, hwcost_wr16, hwcost_skip, (uintptr_t)(base), 0x2000, 256, \
    256, 1, 4, 16384, HWCOST_CCR_NORMAL, false }
#define RUN(label, start, end, passes, base, ccr) { label, FN(start), FN(end), \
    (uintptr_t)(base), 0, 0, 0, 1, passes, (passes) * HWCOST_CODE_INSNS, ccr, false }

static void
on_vblank_out(void *context)
{
    (void)context;
    vblanks++;
    smpc_peripheral_intback_issue();
}

void
user_init(void)
{
    smpc_peripheral_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_8);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE,
        VDP2_TVMD_HORZ_NORMAL_A, VDP2_TVMD_VERT_224);
    vdp2_tvmd_display_clear();
}

/*
 * The slave's entry, called by Yaul's polling loop on each notify. Its FRT
 * counts /8 (Yaul's slave init), as the master's does here.
 */
static void
slave_entry(void)
{
    cpu_cache_enable();
    CTW(s_sig) = 0x51A7E000UL | (uint32_t)cpu_dual_executor_get();
    const uint32_t job = CTW(s_job);
    uint32_t loops = 0u;
    switch (job) {
    case JOB_ADD:
        CTW(s_running) = 1u;
        while (CTW(s_stop) == 0u) {
            hwcost_add4(0u, 1024u); /* in the cache after the first pass */
            loops++;
        }
        break;
    case JOB_READ:
        CTW(s_running) = 1u;
        while (CTW(s_stop) == 0u) {
            hwcost_rd32(CT(slave_buf), SLAVE_BUF_BYTES / 64u);
            loops++;
        }
        break;
    case JOB_STORE:
        CTW(s_running) = 1u;
        while (CTW(s_stop) == 0u) {
            hwcost_wr32((uintptr_t)slave_buf, SLAVE_BUF_BYTES / 64u);
            loops++;
        }
        break;
    case JOB_ROWS:
        cpu_cache_purge(); /* the master wrote the row table on its stack */
        for (unsigned i = 0; i < ROWS; i++) {
            hwcost_measure(&s_rows[i], &s_slave_results[i]);
        }
        cpu_cache_purge();
        cpu_dual_master_notify(); /* the master waits on its FTCSR ICF */
        return;
    case JOB_ACK:
        CTW(s_ack) = CTW(s_req);
        return;
    case JOB_SLEEP:
        for (;;) {
            __asm__ volatile("sleep");
        }
    default: /* JOB_CACHE_ON */
        return;
    }
    CTW(s_loops) = loops;
    CTW(s_running) = 0u;
}

static bool
wait_word(volatile uint32_t *word, uint32_t value)
{
    for (uint32_t i = 0; i < WAIT_POLLS; i++) {
        if (*word == value) {
            return true;
        }
    }
    return false;
}

static void
give_job(uint32_t job)
{
    CTW(s_job) = job;
    cpu_dual_slave_notify();
}

/* The master's FRT input-capture flag, set by the slave's SINIT write. */
static void
master_flag_clear(void)
{
    MEMORY_WRITE_AND(8, CPU(FTCSR), (uint8_t)~0x80u);
}

static bool
master_flag_wait(void)
{
    for (uint32_t i = 0; i < WAIT_POLLS * 16u; i++) {
        if ((MEMORY_READ(8, CPU(FTCSR)) & 0x80u) != 0u) {
            master_flag_clear();
            return true;
        }
    }
    return false;
}

static void
draw(unsigned screen)
{
    static const char k_page[SCREENS][4] = { "1/9", "2/9", "3/9", "4/9", "5/9", "6/9",
        "7/9", "8/9", "9/9" };
    dbgio_puts("\x1B[H\x1B[2J");
    dbgio_puts("  SATURN HW DUAL EXP-0082      ");
    dbgio_puts(k_page[screen]);
    dbgio_puts("\n");
    if (screen < STATES) {
        dbgio_puts(k_state_name[screen]);
        dbgio_puts("  SH-2 CYCLES PER UNIT\n");
        for (unsigned i = 0; i < ROWS; i++) {
            dbgio_puts("  ");
            dbgio_puts(state_lines[screen][i]);
            dbgio_puts("\n");
        }
    } else if (screen == STATES) {
        dbgio_puts("  SLAVE MEASURES, MASTER WAITS\n  SH-2 CYCLES PER UNIT\n");
        for (unsigned i = 0; i < ROWS; i++) {
            dbgio_puts("  ");
            dbgio_puts(slave_lines[i]);
            dbgio_puts("\n");
        }
    } else {
        dbgio_puts("  ");
        dbgio_puts(state_line);
        dbgio_puts("\n");
        for (unsigned i = 0; i < sizeof(info_lines) / sizeof(info_lines[0]); i++) {
            dbgio_puts("  ");
            dbgio_puts(info_lines[i]);
            dbgio_puts("\n");
        }
    }
}

static void
measure_rows(const hwcost_row_t *rows, char lines[ROWS][LINE_CAP])
{
    for (unsigned i = 0; i < ROWS; i++) {
        hwcost_result_t result;
        hwcost_measure(&rows[i], &result);
        hwcost_format(lines[i], LINE_CAP, rows[i].label,
            hwcost_cycles_x100(result.ticks, rows[i].units, result.overhead_ticks,
                result.overflowed));
    }
}

int
main(void)
{
    hwcost_code_fill(code_hi, false);
    hwcost_code_fill(code_mix, true);
    memcpy((void *)LOW_CODE, code_hi, sizeof(code_hi));

    /* As main.c: sound CPU off, VDP1 idle, display off (EXP-0035). */
    const uint8_t sndoff = smpc_smc_sndoff_call();
    uint8_t sshoff = 0u;
    vdp1_env_stop();
    for (unsigned i = 0; i < 2; i++) {
        vdp2_sync();
        vdp2_sync_wait();
    }

    const hwcost_row_t rows[ROWS] = {
        { "CAL LOOP", hwcost_cal, hwcost_ret, 0, 0, 25000, 0, 1, 4, 100000, HWCOST_CCR_NORMAL, false },
        { "CODE HOT", hwcost_add4, hwcost_cal, 0, 0, 4096, 4096, 1, 1, 16384, HWCOST_CCR_NORMAL, true },
        RUN("CODE HI", code_hi, END(code_hi), CODE_PASSES, 0, HWCOST_CCR_NORMAL),
        RUN("CODE HI CT", CT(code_hi), CT(END(code_hi)), 1, 0, HWCOST_CCR_NORMAL),
        RUN("CODE LO", LOW_CODE, LOW_END, CODE_PASSES, 0, HWCOST_CCR_NORMAL),
        RUN("CODE LO CT", CT(LOW_CODE), CT(LOW_END), 1, 0, HWCOST_CCR_NORMAL),
        SEQ("RD HI SEQ", hwcost_rd32, data_hi),
        HOT("RD HI HOT", hwcost_rd32, data_hi),
        SEQ("RD LO SEQ", hwcost_rd32, LOW_DATA),
        HOT("RD LO HOT", hwcost_rd32, LOW_DATA),
        SEQ("RD HI CT", hwcost_rd32, CT(data_hi)),
        SEQ("RD LO CT", hwcost_rd32, CT(LOW_DATA)),
        SEQ("WR32 HI SEQ", hwcost_wr32, data_hi),
        HOT("WR32 HI HOT", hwcost_wr32, data_hi),
        SEQ("WR32 LO SEQ", hwcost_wr32, LOW_DATA),
        HOT("WR32 LO HOT", hwcost_wr32, LOW_DATA),
        SEQ8("WR8 HI SEQ", data_hi),
        SEQ8("WR8 LO SEQ", LOW_DATA),
        BUS16("WR VDP2", VDP2_STORES),
        BUS16("WR VDP1", VDP1_STORES),
        BUS16("WR SND", SOUND_STORES),
        RUN("MIX NORM", code_mix, END(code_mix), CODE_PASSES, mix_block, HWCOST_CCR_NORMAL),
        RUN("MIX OD", code_mix, END(code_mix), CODE_PASSES, mix_block, HWCOST_CCR_OD),
        RUN("MIX ID", code_mix, END(code_mix), CODE_PASSES, mix_block, HWCOST_CCR_ID),
    };
    s_rows = rows;
    CTW(s_sig) = 0u;
    CTW(s_stop) = 0u;
    CTW(s_running) = 0u;

    const uint8_t mask = cpu_intc_mask_get();
    const uint16_t tvmd_before = MEMORY_READ(16, VDP2(TVMD));
    const uint16_t edsr_before = MEMORY_READ(16, VDP1(EDSR));
    uint32_t loops[3] = { 0u, 0u, 0u };
    bool started[3] = { false, false, false };
    bool rows_done = false;
    uint32_t trip_ticks = 0u;
    bool trip_ok = true;

    cpu_dual_slave_set(slave_entry);
    for (unsigned state = 0; state < STATES; state++) {
        /* Set the slave up with interrupts as booted. */
        cpu_intc_mask_set(mask);
        if (state == 1u) {
            give_job(JOB_CACHE_ON);
            (void)wait_word(&CTW(s_sig), 0x51A7E001UL);
        } else if (state >= 2u && state <= 4u) {
            CTW(s_stop) = 0u;
            give_job(state == 2u ? JOB_ADD : state == 3u ? JOB_READ : JOB_STORE);
            started[state - 2u] = wait_word(&CTW(s_running), 1u);
        } else if (state == 5u) {
            /* Slave measures, then handoffs, then SLEEP. */
            master_flag_clear();
            give_job(JOB_ROWS);
            rows_done = master_flag_wait();
            for (unsigned i = 0; i < ROWS; i++) {
                const hwcost_result_t *r = (const hwcost_result_t *)CT(&s_slave_results[i]);
                hwcost_format(slave_lines[i], LINE_CAP, rows[i].label,
                    hwcost_cycles_x100(r->ticks, rows[i].units, r->overhead_ticks,
                        r->overflowed));
            }
            cpu_intc_mask_set(15);
            CTW(s_job) = JOB_ACK;
            for (unsigned c = 0; c < TRIP_CHUNKS; c++) {
                cpu_frt_count_set(0);
                for (uint32_t t = 0; t < TRIPS_PER_CHUNK; t++) {
                    const uint32_t req = c * TRIPS_PER_CHUNK + t + 1u;
                    CTW(s_req) = req;
                    cpu_dual_slave_notify();
                    if (!wait_word(&CTW(s_ack), req)) {
                        trip_ok = false;
                    }
                }
                trip_ticks += cpu_frt_count_get();
            }
            cpu_intc_mask_set(mask);
            give_job(JOB_SLEEP);
        } else if (state == 6u) {
            sshoff = smpc_smc_sshoff_call();
        }
        cpu_intc_mask_set(15);
        measure_rows(rows, state_lines[state]);
        if (state >= 2u && state <= 4u) {
            CTW(s_stop) = 1u;
            (void)wait_word(&CTW(s_running), 0u);
            loops[state - 2u] = CTW(s_loops);
        }
    }

    hwcost_format_state(state_line, LINE_CAP, tvmd_before, MEMORY_READ(16, VDP2(TVMD)),
        edsr_before, MEMORY_READ(16, VDP1(EDSR)), sndoff, sshoff);
    const uint32_t sig = CTW(s_sig);
    hwcost_format_raw(info_lines[0], LINE_CAP, "SLAVE SIG", sig >> 16, sig & 0xFFFFu, 0u);
    /* FRT/8 ticks for 1,024 handoffs, as cycles per handoff. */
    hwcost_format(info_lines[1], LINE_CAP, "HANDOFF",
        trip_ok ? hwcost_cycles_x100(trip_ticks, TRIP_CHUNKS * TRIPS_PER_CHUNK, 0u,
                      trip_ticks == 0u)
                : HWCOST_X100_OVF);
    hwcost_format_raw(info_lines[2], LINE_CAP, "HANDOFF TK", trip_ticks, 0u,
        trip_ok ? 1u : 0u);
    hwcost_format_raw(info_lines[3], LINE_CAP, "SLAVE ROWS", rows_done ? 1u : 0u, 0u, 0u);
    static const char *const k_loop_label[3] = { "LOOPS ADD", "LOOPS RD", "LOOPS WR" };
    for (unsigned i = 0; i < 3u; i++) {
        hwcost_format_raw(info_lines[4u + i], LINE_CAP, k_loop_label[i], loops[i],
            started[i] ? 1u : 0u, 0u);
    }
    hwcost_format_raw(info_lines[7], LINE_CAP, "ROWS", ROWS, STATES, 0u);
    cpu_intc_mask_set(mask);
    vdp1_env_default_set();

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
    vdp2_tvmd_display_set();

    unsigned screen = 0;
    uint32_t switch_at = vblanks + SWITCH_VBLANKS;
    uint16_t previous = 0;
    for (;;) {
        smpc_peripheral_process();
        smpc_peripheral_digital_t pad = { 0 };
        smpc_peripheral_digital_port(1, &pad);
        const uint16_t down = pad.connected ? (pad.pressed.raw & PERIPHERAL_DIGITAL_ALL) : 0;
        if ((down & ~previous) != 0 || (int32_t)(vblanks - switch_at) >= 0) {
            screen = (screen + 1u) % SCREENS;
            switch_at = vblanks + SWITCH_VBLANKS;
        }
        previous = down;

        draw(screen);
        dbgio_flush();
        vdp2_sync();
        vdp2_sync_wait();
    }
}
