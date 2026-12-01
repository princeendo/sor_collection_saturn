/*
 * HW-BSC (EXP-0084): is the master's penalty for a running slave SH-2 set by
 * the slave's bus state controller, or fixed by the hardware? Built by
 * `HWCOST_SLAVE_MODES=3 saturn/hwcost/build.sh` from this file. The row
 * table and the row code (rows.c) are EXP-0035's, as in HW-DUAL (dual.c).
 *
 * EXP-0082 found that on the console a slave in its cache, or asleep, costs
 * the master as much as Mednafen charges, and only SSHOFF removes the cost.
 * Yaul's slave start never writes the slave's bus state controller, so its
 * settings are the BIOS's. This image shows both CPUs' bus state controller
 * registers, then times the master's rows in four slave states:
 *
 *  1. the slave polling in Yaul's loop with its cache on (HW-DUAL screen 2);
 *  2. the same after the slave stops its own refresh (RTCSR clock select 0,
 *     MCR RFSH 0);
 *  3. the slave in software standby (SBYCR SBY, then SLEEP), refresh still
 *     off: its clock stops and only a reset or NMI wakes it, so no state
 *     can follow but SSHOFF (and no plain SLEEP state with refresh off:
 *     restarting the slave would restore the BIOS's settings);
 *  4. the slave stopped by SSHOFF.
 *
 * Screen 1 shows the registers (the slave's before and after the refresh
 * change), screens 2-5 the master's cycles per unit in each state. Any pad 1
 * button advances; screens also advance every 5 seconds.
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
    VDP2_STORES = 0x25E40000,
    VDP1_STORES = 0x25C40000,
    SOUND_STORES = 0x25A10000,
    DATA_BYTES = 0x10000,
    SEQ_CHUNK_BYTES = 0x4000,
    HOT_BYTES = 0x400,
    CODE_PASSES = 8,
    SWITCH_VBLANKS = 300,
    ROWS = 24,
    LINE_CAP = 40,
    STATES = 4,
    SCREENS = STATES + 1,
    WAIT_POLLS = 4000000,
    REGS = 9,
    REG_LINES = REGS + 4,
};

/* The bus state controller (32-bit, written with H'A55A in the upper half),
 * then SBYCR and CCR (8-bit). */
#define BSC_BCR1 0xFFFFFFE0UL
#define BSC_BCR2 0xFFFFFFE4UL
#define BSC_WCR 0xFFFFFFE8UL
#define BSC_MCR 0xFFFFFFECUL
#define BSC_RTCSR 0xFFFFFFF0UL
#define BSC_RTCNT 0xFFFFFFF4UL
#define BSC_RTCOR 0xFFFFFFF8UL
#define REG_SBYCR 0xFFFFFE91UL
#define REG_CCR 0xFFFFFE92UL
#define BSC_KEY 0xA55A0000UL
#define MCR_RFSH 0x0008UL /* bit 3; bit 2 is RMD */
#define RTCSR_CKS 0x0038UL
#define RTCSR_CMIE 0x0040UL
#define SBYCR_SBY 0x80u

static const char *const k_reg_name[REGS] = { "BCR1", "BCR2", "WCR", "MCR", "RTCSR", "RTCNT",
    "RTCOR", "SBYCR", "CCR" };

static uint8_t data_hi[DATA_BYTES] __aligned(64);
static uint16_t code_hi[HWCOST_CODE_WORDS] __aligned(16);
static uint16_t code_mix[HWCOST_CODE_WORDS] __aligned(16);
static uint32_t mix_block[16] __aligned(64);

static const char *const k_state_name[STATES] = {
    "  MASTER, SLAVE POLLING, CACHE ON\n",
    "  MASTER, SLAVE POLLING, REFRESH OFF\n",
    "  MASTER, SLAVE IN SOFTWARE STANDBY\n",
    "  MASTER, SLAVE OFF (SSHOFF)\n",
};
static char state_lines[STATES][ROWS][LINE_CAP];
static char reg_lines[REG_LINES][LINE_CAP];

/* Shared words, each on its own cache line, used only through CTW(). */
static uint32_t s_sig __aligned(16);
static uint32_t s_done __aligned(16);
enum { JOB_CACHE_ON, JOB_REGS, JOB_REFRESH_OFF, JOB_STANDBY };
static uint32_t s_job __aligned(16);
/* The slave's registers before and after JOB_REFRESH_OFF, read through CT. */
static uint32_t s_slave_before[REGS] __aligned(16);
static uint32_t s_slave_after[REGS] __aligned(16);

static volatile uint32_t vblanks;

#define END(code) ((uintptr_t)&(code)[HWCOST_CODE_INSNS])
#define LOW_END (LOW_CODE + 2u * HWCOST_CODE_INSNS)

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

static void
regs_read(volatile uint32_t *out)
{
    out[0] = MEMORY_READ(32, BSC_BCR1);
    out[1] = MEMORY_READ(32, BSC_BCR2);
    out[2] = MEMORY_READ(32, BSC_WCR);
    out[3] = MEMORY_READ(32, BSC_MCR);
    out[4] = MEMORY_READ(32, BSC_RTCSR);
    out[5] = MEMORY_READ(32, BSC_RTCNT);
    out[6] = MEMORY_READ(32, BSC_RTCOR);
    out[7] = MEMORY_READ(8, REG_SBYCR);
    out[8] = MEMORY_READ(8, REG_CCR);
}

/* The slave's entry, called by Yaul's polling loop on each notify. */
static void
slave_entry(void)
{
    cpu_cache_enable();
    CTW(s_sig) = 0x51A7E000UL | (uint32_t)cpu_dual_executor_get();
    switch (CTW(s_job)) {
    case JOB_REGS:
        regs_read((volatile uint32_t *)CT(s_slave_before));
        break;
    case JOB_REFRESH_OFF: {
        /* Stop the refresh counter's clock and its interrupt, then refresh. */
        const uint32_t rtcsr = MEMORY_READ(32, BSC_RTCSR) & 0xFFu;
        MEMORY_WRITE(32, BSC_RTCSR, BSC_KEY | (rtcsr & ~(RTCSR_CKS | RTCSR_CMIE)));
        const uint32_t mcr = MEMORY_READ(32, BSC_MCR) & 0xFFFFu;
        MEMORY_WRITE(32, BSC_MCR, BSC_KEY | (mcr & ~MCR_RFSH));
        regs_read((volatile uint32_t *)CT(s_slave_after));
        break;
    }
    case JOB_STANDBY:
        CTW(s_done) = JOB_STANDBY;
        MEMORY_WRITE(8, REG_SBYCR, (uint8_t)(MEMORY_READ(8, REG_SBYCR) | SBYCR_SBY));
        for (;;) {
            __asm__ volatile("sleep");
        }
    default: /* JOB_CACHE_ON */
        break;
    }
    CTW(s_done) = CTW(s_job);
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

static bool
run_job(uint32_t job)
{
    CTW(s_done) = 0xFFFFFFFFUL;
    CTW(s_job) = job;
    cpu_dual_slave_notify();
    return wait_word(&CTW(s_done), job);
}

static void
put_hex(char *out, uint32_t v)
{
    static const char k_hex[] = "0123456789ABCDEF";
    for (int i = 7; i >= 0; i--) {
        out[i] = k_hex[v & 0xFu];
        v >>= 4;
    }
}

/* "NAME   MMMMMMMM SSSSSSSS SSSSSSSS": master, slave before, slave after. */
static void
format_reg(char *out, const char *name, uint32_t m, uint32_t sb, uint32_t sa)
{
    memset(out, ' ', 33);
    for (unsigned i = 0; name[i] != '\0' && i < 6u; i++) {
        out[i] = name[i];
    }
    put_hex(&out[6], m);
    put_hex(&out[15], sb);
    put_hex(&out[24], sa);
    out[32] = '\0';
}

static void
draw(unsigned screen)
{
    static const char k_page[SCREENS][4] = { "1/5", "2/5", "3/5", "4/5", "5/5" };
    dbgio_puts("\x1B[H\x1B[2J");
    dbgio_puts("  SATURN HW BSC EXP-0084       ");
    dbgio_puts(k_page[screen]);
    dbgio_puts("\n");
    if (screen == 0u) {
        dbgio_puts("  REG   MASTER   SLAVE    SLAVE OFF\n");
        for (unsigned i = 0; i < REG_LINES; i++) {
            dbgio_puts("  ");
            dbgio_puts(reg_lines[i]);
            dbgio_puts("\n");
        }
    } else {
        dbgio_puts(k_state_name[screen - 1u]);
        dbgio_puts("  SH-2 CYCLES PER UNIT\n");
        for (unsigned i = 0; i < ROWS; i++) {
            dbgio_puts("  ");
            dbgio_puts(state_lines[screen - 1u][i]);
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
    CTW(s_sig) = 0u;

    const uint8_t mask = cpu_intc_mask_get();
    const uint16_t tvmd_before = MEMORY_READ(16, VDP2(TVMD));
    const uint16_t edsr_before = MEMORY_READ(16, VDP1(EDSR));
    uint32_t master_regs[REGS];
    regs_read(master_regs);
    /* Bit n set: job n acknowledged (cache on, registers, refresh off,
     * standby). */
    uint32_t acked = 0u;

    cpu_dual_slave_set(slave_entry);
    for (unsigned state = 0; state < STATES; state++) {
        cpu_intc_mask_set(mask);
        if (state == 0u) {
            acked |= run_job(JOB_CACHE_ON) ? 1u << JOB_CACHE_ON : 0u;
            acked |= run_job(JOB_REGS) ? 1u << JOB_REGS : 0u;
        } else if (state == 1u) {
            acked |= run_job(JOB_REFRESH_OFF) ? 1u << JOB_REFRESH_OFF : 0u;
        } else if (state == 2u) {
            acked |= run_job(JOB_STANDBY) ? 1u << JOB_STANDBY : 0u;
        } else {
            sshoff = smpc_smc_sshoff_call();
        }
        cpu_intc_mask_set(15);
        measure_rows(rows, state_lines[state]);
    }

    for (unsigned i = 0; i < REGS; i++) {
        format_reg(reg_lines[i], k_reg_name[i], master_regs[i],
            CTW(s_slave_before[i]), CTW(s_slave_after[i]));
    }
    char *const sig_line = reg_lines[REGS];
    memcpy(sig_line, "SIG   ", 6);
    put_hex(&sig_line[6], CTW(s_sig));
    memcpy(&sig_line[14], " ACK ", 5);
    put_hex(&sig_line[19], acked);
    sig_line[27] = '\0';
    hwcost_format_state(reg_lines[REGS + 1u], LINE_CAP, tvmd_before,
        MEMORY_READ(16, VDP2(TVMD)), edsr_before, MEMORY_READ(16, VDP1(EDSR)), sndoff, sshoff);
    hwcost_format_raw(reg_lines[REGS + 2u], LINE_CAP, "ROWS", ROWS, STATES, 0u);
    reg_lines[REGS + 3u][0] = '\0';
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
