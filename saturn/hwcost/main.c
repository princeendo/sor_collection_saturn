/*
 * HW-COST (EXP-0035): SH-2 costs of code fetch, data reads and writes, and
 * B-bus stores, as cycles per unit. Every row runs once at boot before the
 * text screen is set up. The results fill two screens; any pad 1 button
 * switches them, and they also switch every 5 seconds by themselves.
 *
 * Built with HWCOST_SLAVE_MODES (EXP-0073), the image runs every row three
 * times: with the slave SH-2 in Yaul's idle loop (as booted), parked in
 * SLEEP with its cache on (EXP-0055's PORT_SLAVE_SLEEP), and stopped by
 * SSHOFF (the default image's state). One screen shows each, then the raw
 * ticks of the last. The default image's code is unchanged.
 */
#include <yaul.h>

#include <string.h>

#include "rows.h"

#define CT(address) ((uintptr_t)(address) | CPU_CACHE_THROUGH)
#define FN(address) ((hwcost_fn_t)(uintptr_t)(address))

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
};

static uint8_t data_hi[DATA_BYTES] __aligned(64);
static uint16_t code_hi[HWCOST_CODE_WORDS] __aligned(16);
static uint16_t code_mix[HWCOST_CODE_WORDS] __aligned(16);
static uint32_t mix_block[16] __aligned(64);

#ifndef HWCOST_SLAVE_MODES
static char result_lines[ROWS][LINE_CAP];
#endif
static char raw_lines[ROWS][LINE_CAP];
static char state_line[LINE_CAP];
#ifdef HWCOST_SLAVE_MODES
enum { MODES = 3, SLAVE_WAIT_POLLS = 1000000 };
static const char *const k_mode_name[MODES] = {
    "  SLAVE: YAUL IDLE LOOP\n", "  SLAVE: SLEEP, CACHE ON\n", "  SLAVE: OFF (SSHOFF)\n",
};
static char mode_lines[MODES][ROWS][LINE_CAP];
static char slave_line[LINE_CAP];
/* Set by the slave in slave_park, read through the cache-through address. */
static volatile uint32_t s_slave_ran;
#define SLAVE_RAN (*(volatile uint32_t *)((uintptr_t)&s_slave_ran | CPU_CACHE_THROUGH))
#endif
static volatile uint32_t vblanks;

#define END(code) ((uintptr_t)&(code)[HWCOST_CODE_INSNS])
#define LOW_END (LOW_CODE + 2u * HWCOST_CODE_INSNS)

/* 16,384 reads or 32-bit stores: four chunks of 16 KiB (SEQ), or four
 * chunks that each cover the same 1 KiB 16 times (HOT, after one untimed
 * warm-up chunk so that only hits are timed). */
#define SEQ(label, fn, base) { label, fn, hwcost_skip, (uintptr_t)(base), SEQ_CHUNK_BYTES, \
    SEQ_CHUNK_BYTES / 64, SEQ_CHUNK_BYTES / 64, 1, DATA_BYTES / SEQ_CHUNK_BYTES, 16384, \
    HWCOST_CCR_NORMAL, false }
#define HOT(label, fn, base) { label, fn, hwcost_skip, (uintptr_t)(base), 0, HOT_BYTES / 64, \
    HOT_BYTES / 64, 16, 4, 16384, HWCOST_CCR_NORMAL, true }
/* 65,536 byte stores: 16 chunks of 4 KiB. */
#define SEQ8(label, base) { label, hwcost_wr8, hwcost_skip, (uintptr_t)(base), 0x1000, 256, \
    256, 1, 16, 65536, HWCOST_CCR_NORMAL, false }
/* 16,384 16-bit stores: four chunks of 8 KiB. */
#define BUS16(label, base) { label, hwcost_wr16, hwcost_skip, (uintptr_t)(base), 0x2000, 256, \
    256, 1, 4, 16384, HWCOST_CCR_NORMAL, false }
/* The 16,384-instruction run, one pass per chunk, against its own rts. */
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

#ifdef HWCOST_SLAVE_MODES
/* Runs on the slave SH-2: its cache on, then SLEEP for good (EXP-0055). */
static void
slave_park(void)
{
    SLAVE_RAN = 0x51A7E000UL | (uint32_t)cpu_dual_executor_get();
    cpu_cache_enable();
    for (;;) {
        __asm__ volatile("sleep");
    }
}

static void
draw(unsigned screen)
{
    static const char k_page[MODES + 1][4] = { "1/4", "2/4", "3/4", "4/4" };
    dbgio_puts("\x1B[H\x1B[2J");
    dbgio_puts("  SATURN HW COST EXP-0073      ");
    dbgio_puts(k_page[screen]);
    dbgio_puts("\n");
    if (screen < MODES) {
        dbgio_puts(k_mode_name[screen]);
        dbgio_puts("  SH-2 CYCLES PER UNIT\n");
    } else {
        dbgio_puts("  OFF: ROW, EMPTY, MAX CHUNK TICKS\n  ");
        dbgio_puts(state_line);
        dbgio_puts("\n  ");
        dbgio_puts(slave_line);
        dbgio_puts("\n");
    }
    for (unsigned i = 0; i < ROWS; i++) {
        dbgio_puts("  ");
        dbgio_puts(screen < MODES ? mode_lines[screen][i] : raw_lines[i]);
        dbgio_puts("\n");
    }
}
#else
static void
draw(unsigned screen)
{
    dbgio_puts("\x1B[H\x1B[2J");
    if (screen == 0) {
        dbgio_puts("  SATURN HW COST EXP-0035      1/2\n"
                   "  SH-2 CYCLES PER UNIT\n\n");
    } else {
        dbgio_puts("  SATURN HW COST EXP-0035      2/2\n"
                   "  FRT/8 TICKS: ROW, EMPTY, MAX CHUNK\n  ");
        dbgio_puts(state_line);
        dbgio_puts("\n");
    }
    for (unsigned i = 0; i < ROWS; i++) {
        dbgio_puts("  ");
        dbgio_puts(screen == 0 ? result_lines[i] : raw_lines[i]);
        dbgio_puts("\n");
    }
}
#endif

int
main(void)
{
    hwcost_code_fill(code_hi, false);
    hwcost_code_fill(code_mix, true);
    memcpy((void *)LOW_CODE, code_hi, sizeof(code_hi));

    /*
     * Hardware state for all rows (the B-bus rows depend on it), held until
     * the last row because interrupts stay masked:
     * - sound CPU off: SNDOFF returns once the SMPC clears SF, i.e. the
     *   command has completed; it stays off afterwards.
     * - slave SH-2 off: SSHOFF, completed the same way; never restarted.
     * - VDP1 idle: vdp1_env_stop() writes PTMR = 0 (no plot trigger) and
     *   ENDR (ends any plot in progress).
     * - VDP2 display off: user_init cleared TVMD.DISP in the SDK's shadow
     *   registers; vdp2_sync() commits them to VDP2 at the next VBlank.
     *   Two syncs let two VBlanks pass after the VDP1 stop. (Polling TVSTAT
     *   for VBlank-out hung in Mednafen once the display was off; Yaul's
     *   own wait skips that step when DISP is clear.)
     */
    const uint8_t sndoff = smpc_smc_sndoff_call();
#ifdef HWCOST_SLAVE_MODES
    uint8_t sshoff = 0u; /* sent before the last mode */
#else
    const uint8_t sshoff = smpc_smc_sshoff_call();
#endif
    vdp1_env_stop();
    for (unsigned i = 0; i < 2; i++) {
        vdp2_sync();
        vdp2_sync_wait();
    }

    /* Built at run time: cache-through addresses are not link-time constants. */
    const hwcost_row_t rows[ROWS] = {
        /* Four chunks of 25,000 iterations keep a slow loop clear of OVF. */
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

    /* Interrupt handlers stay out of the rows and of the arithmetic below
     * (the BIOS dispatcher does not keep MACH/MACL, EXP-0034). */
    const uint8_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    const uint16_t tvmd_before = MEMORY_READ(16, VDP2(TVMD));
    const uint16_t edsr_before = MEMORY_READ(16, VDP1(EDSR));
#ifdef HWCOST_SLAVE_MODES
    for (unsigned mode = 0; mode < MODES; mode++) {
        if (mode == 1u) {
            /* Interrupts back on while the slave is handed slave_park. */
            cpu_intc_mask_set(mask);
            cpu_dual_slave_set(slave_park);
            cpu_dual_slave_notify();
            for (uint32_t i = 0; i < SLAVE_WAIT_POLLS && SLAVE_RAN == 0u; i++) {
            }
            cpu_intc_mask_set(15);
        } else if (mode == 2u) {
            cpu_intc_mask_set(mask);
            sshoff = smpc_smc_sshoff_call();
            cpu_intc_mask_set(15);
        }
        for (unsigned i = 0; i < ROWS; i++) {
            hwcost_result_t result;
            hwcost_measure(&rows[i], &result);
            hwcost_format(mode_lines[mode][i], LINE_CAP, rows[i].label,
                hwcost_cycles_x100(result.ticks, rows[i].units, result.overhead_ticks,
                    result.overflowed));
            hwcost_format_raw(raw_lines[i], LINE_CAP, rows[i].label, result.ticks,
                result.overhead_ticks, result.max_chunk_ticks);
        }
    }
    /* "SLAVE RAN" 20903 57345 (0x51A7, 0xE001) when the slave ran slave_park. */
    hwcost_format_raw(slave_line, LINE_CAP, "SLAVE RAN", SLAVE_RAN >> 16, SLAVE_RAN & 0xFFFFu,
        0u);
#else
    for (unsigned i = 0; i < ROWS; i++) {
        hwcost_result_t result;
        hwcost_measure(&rows[i], &result);
        hwcost_format(result_lines[i], LINE_CAP, rows[i].label,
            hwcost_cycles_x100(result.ticks, rows[i].units, result.overhead_ticks,
                result.overflowed));
        hwcost_format_raw(raw_lines[i], LINE_CAP, rows[i].label, result.ticks,
            result.overhead_ticks, result.max_chunk_ticks);
    }
#endif
    hwcost_format_state(state_line, LINE_CAP, tvmd_before, MEMORY_READ(16, VDP2(TVMD)),
        edsr_before, MEMORY_READ(16, VDP1(EDSR)), sndoff, sshoff);
    cpu_intc_mask_set(mask);
    /* Give VDP1 back the SDK's default environment; the sound CPU stays off. */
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
#ifdef HWCOST_SLAVE_MODES
            screen = (screen + 1u) % (MODES + 1u);
#else
            screen ^= 1u;
#endif
            switch_at = vblanks + SWITCH_VBLANKS;
        }
        previous = down;

        draw(screen);
        dbgio_flush();
        vdp2_sync();
        vdp2_sync_wait();
    }
}
