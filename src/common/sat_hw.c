#include "sat_hw.h"

#include <yaul.h>

#define BIOS_SCU_IHR_TABLE 0x06000900UL
#define SCU_VECTOR_FIRST   0x40u
#define SCU_VECTORS        32u
#define SCU_IMS            0x25FE00A0UL
#define SOUND_RAM          0x25A00000UL
#define SCSP_REGS          0x25B00000UL
#define SCSP_MASTER        0x400u
#define SCSP_DSP_MPRO      0x800u
#define SCSP_DSP_MPRO_WORDS 512u
#define START_WAIT_TICKS   21000u /* FRT/128 ticks, about 0.1 s */

typedef void (*scu_ihr_t)(void);
static volatile scu_ihr_t s_scu_ihr[SCU_VECTORS];
static volatile uint32_t s_intback_paused;
static volatile sat_hw_smpc_mark_t s_smpc_mark;
static volatile bool s_intback_timed;

#define SCU_VECTOR_SMPC 7u /* 0x47, System Manager: the SMPC's INTBACK results */
#define VDP2_EXTEN      0x25F80002UL
#define VDP2_VCNT       0x25F8000AUL
#define SMPC_IREG0      0x20100001UL /* IREG1, IREG2 at +2, +4 */
#define SMPC_COMREG     0x2010001FUL
#define SMPC_SF         0x20100063UL

/*
 * The BIOS calls SCU handlers saving r0-r7, PR and GBR but not MACH/MACL;
 * Yaul's handlers multiply, so an interrupt between a multiply and the read
 * of its result corrupts it (EXP-0034). Each handler runs through a wrapper.
 */
static inline __attribute__((always_inline)) void
scu_ihr_call(unsigned vector)
{
    uint32_t mach;
    uint32_t macl;
    __asm__ volatile("sts mach,%0\n\tsts macl,%1" : "=r"(mach), "=r"(macl));
    s_scu_ihr[vector]();
    if (vector == SCU_VECTOR_SMPC) {
        /* When the SMPC's results came, as a scanline (reading EXTEN
         * latches HCNT and VCNT while EXTEN.EXLTEN is 0). Not the
         * FRT: a read here could fall between the interrupted code's FRCH
         * and FRCL reads. */
        (void)MEMORY_READ(16, VDP2_EXTEN);
        s_smpc_mark.vcnt = MEMORY_READ(16, VDP2_VCNT);
        s_smpc_mark.count++;
    }
    __asm__ volatile("lds %0,mach\n\tlds %1,macl" : : "r"(mach), "r"(macl));
}

#define SCU_WRAP(n) static void scu_wrap_##n(void) { scu_ihr_call(n); }
SCU_WRAP(0) SCU_WRAP(1) SCU_WRAP(2) SCU_WRAP(3) SCU_WRAP(4) SCU_WRAP(5) SCU_WRAP(6) SCU_WRAP(7)
SCU_WRAP(8) SCU_WRAP(9) SCU_WRAP(10) SCU_WRAP(11) SCU_WRAP(12) SCU_WRAP(13) SCU_WRAP(14) SCU_WRAP(15)
SCU_WRAP(16) SCU_WRAP(17) SCU_WRAP(18) SCU_WRAP(19) SCU_WRAP(20) SCU_WRAP(21) SCU_WRAP(22) SCU_WRAP(23)
SCU_WRAP(24) SCU_WRAP(25) SCU_WRAP(26) SCU_WRAP(27) SCU_WRAP(28) SCU_WRAP(29) SCU_WRAP(30) SCU_WRAP(31)
static const scu_ihr_t k_scu_wraps[SCU_VECTORS] = {
    scu_wrap_0, scu_wrap_1, scu_wrap_2, scu_wrap_3, scu_wrap_4, scu_wrap_5, scu_wrap_6, scu_wrap_7,
    scu_wrap_8, scu_wrap_9, scu_wrap_10, scu_wrap_11, scu_wrap_12, scu_wrap_13, scu_wrap_14,
    scu_wrap_15, scu_wrap_16, scu_wrap_17, scu_wrap_18, scu_wrap_19, scu_wrap_20, scu_wrap_21,
    scu_wrap_22, scu_wrap_23, scu_wrap_24, scu_wrap_25, scu_wrap_26, scu_wrap_27, scu_wrap_28,
    scu_wrap_29, scu_wrap_30, scu_wrap_31,
};

void
scu_ihr_guard(void)
{
    volatile uint32_t *const table =
        (volatile uint32_t *)(BIOS_SCU_IHR_TABLE + 4u * SCU_VECTOR_FIRST);
    for (unsigned v = 0; v < SCU_VECTORS; v++) {
        const scu_ihr_t handler = (scu_ihr_t)table[v];
        if (handler != k_scu_wraps[v]) {
            s_scu_ihr[v] = handler; /* before the wrapper can be called */
            table[v] = (uint32_t)k_scu_wraps[v];
        }
    }
}

const volatile sat_hw_smpc_mark_t *
sat_hw_smpc_mark(void)
{
    return &s_smpc_mark;
}

static void
scu_ihr_unguard(void)
{
    volatile uint32_t *const table =
        (volatile uint32_t *)(BIOS_SCU_IHR_TABLE + 4u * SCU_VECTOR_FIRST);
    for (unsigned v = 0; v < SCU_VECTORS; v++) {
        if ((scu_ihr_t)table[v] == k_scu_wraps[v]) {
            table[v] = (uint32_t)s_scu_ihr[v];
        }
    }
}

static void
vblank_out_idle(void *context)
{
    (void)context;
}

static void
intback_issue_timed(void)
{
    /* smpc_peripheral_intback_issue, with IREG1 bit 1 (OPE) clear: the
     * SMPC times the peripheral read to end just before VBlank-in. */
    if ((MEMORY_READ(8, SMPC_SF) & 1u) != 0u) {
        /* The last INTBACK is still running: it was issued late (this
         * handler waited behind a long VBlank-in handler), so the SMPC
         * timed it for the VBlank-in after the next; the wait can last
         * most of a frame (M2.2b). Counted. */
        s_smpc_mark.spins++;
        while ((MEMORY_READ(8, SMPC_SF) & 1u) != 0u) {
        }
    }
    MEMORY_WRITE(8, SMPC_SF, 1u);
    MEMORY_WRITE(8, SMPC_IREG0, 0x01u);      /* the status, then the peripherals */
    MEMORY_WRITE(8, SMPC_IREG0 + 2u, 0x58u); /* both ports 255-byte mode, PEN, OPE 0 */
    MEMORY_WRITE(8, SMPC_IREG0 + 4u, 0xF0u);
    MEMORY_WRITE(8, SMPC_COMREG, 0x10u);     /* INTBACK */
}

void
sat_hw_intback_timed(bool on)
{
    s_intback_timed = on;
}

static void
on_vblank_out(void *context)
{
    (void)context;
    if (!s_intback_paused) {
        if (s_intback_timed) {
            intback_issue_timed();
        } else {
            smpc_peripheral_intback_issue();
        }
    }
}

/* An INTBACK issued at the last VBlank-out has finished by the next VBlank-in. */
static void
intback_quiesce(void)
{
    s_intback_paused = 1u;
    vdp2_tvmd_vblank_in_next_wait(2);
}

static void
scsp_silence(void)
{
    for (unsigned slot = 0; slot < 32u; slot++) {
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u + 0x16u, 0u); /* no direct send */
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u, 0u);         /* key off */
    }
    MEMORY_WRITE(16, SCSP_REGS, 0x1000u); /* KYONEX */
}

/* The idle 68EC000 program: sign the handshake, then wait.
 *   move.w #$5351,($0F06).w ; bra.s * */
static const uint8_t k_idle68k[] = { 0x31, 0xFC, 0x53, 0x51, 0x0F, 0x06, 0x60, 0xFE };

typedef struct {
    const uint8_t *prog;
    size_t size;
} prog_load_t;

/* Vectors (SSP 0x0F00, entry SAT_SOUND_ORIGIN, the rest to the program's
 * last word) and the program. */
void
sat_hw_sound_load_program(const uint8_t *prog, size_t prog_size)
{
    const uint32_t halt = SAT_SOUND_ORIGIN + (uint32_t)((prog_size - 2u) & ~1u);
    for (unsigned v = 0; v < 256u; v++) {
        const uint32_t to = v == 0u ? 0x00000F00u : v == 1u ? SAT_SOUND_ORIGIN : halt;
        MEMORY_WRITE(16, SOUND_RAM + 4u * v, (uint16_t)(to >> 16));
        MEMORY_WRITE(16, SOUND_RAM + 4u * v + 2u, (uint16_t)to);
    }
    for (size_t i = 0; i + 1u < prog_size; i += 2u) {
        MEMORY_WRITE(16, SOUND_RAM + SAT_SOUND_ORIGIN + i, (uint16_t)((prog[i] << 8) | prog[i + 1u]));
    }
}

static void
load_prog(void *ctx)
{
    const prog_load_t *const p = ctx;
    sat_hw_sound_load_program(p->prog, p->size);
}

uint32_t
sat_hw_sound_start_with(sat_hw_sound_loader_t load, void *ctx)
{
    const uint32_t was_paused = s_intback_paused;
    intback_quiesce();
    uint32_t tries_done = 0u;
    for (unsigned tries = 1; tries <= SAT_SOUND_START_TRIES; tries++) {
        smpc_smc_sndoff_call();
        MEMORY_WRITE(16, SCSP_REGS + SCSP_MASTER, 0x0200u); /* 4 Mbit, volume 0 while loading */
        scsp_silence();
        /* The BIOS's DSP program writes its ring into Sound RAM (EXP-0054). */
        for (unsigned i = 0; i < SCSP_DSP_MPRO_WORDS; i++) {
            MEMORY_WRITE(16, SCSP_REGS + SCSP_DSP_MPRO + 2u * i, 0u);
        }
        load(ctx);
        MEMORY_WRITE(16, SOUND_RAM + SAT_SOUND_STATUS, 0u);
        MEMORY_WRITE(16, SCSP_REGS + SCSP_MASTER, 0x020Fu); /* 4 Mbit, master volume 15 */
        smpc_smc_sndon_call();
        const uint16_t start = sat_hw_frt();
        while ((uint16_t)(sat_hw_frt() - start) < START_WAIT_TICKS) {
            if (MEMORY_READ(16, SOUND_RAM + SAT_SOUND_STATUS) == SAT_SOUND_MAGIC) {
                tries_done = tries;
                break;
            }
        }
        if (tries_done != 0u) {
            break;
        }
    }
    s_intback_paused = was_paused;
    return tries_done;
}

uint32_t
sat_hw_sound_start(const uint8_t *prog, size_t prog_size)
{
    if (prog == NULL || prog_size < 2u) {
        prog = k_idle68k;
        prog_size = sizeof(k_idle68k);
    }
    prog_load_t p = { prog, prog_size };
    return sat_hw_sound_start_with(load_prog, &p);
}

/* libyaul's cd_block_cmd_execute sends nothing, and returns -1, while the CD
 * block's HIRQ CMOK (bit 0) is clear. */
static void
cd_cmok_wait(void)
{
    while ((MEMORY_READ(16, 0x25890008UL) & 0x0001u) == 0u) {
    }
}

void
sat_hw_init(sat_hw_info_t *info, const uint8_t *prog, size_t prog_size)
{
    sat_hw_boot_mark(1u);
#ifdef SAT_CD_DIRTY_TEST
    /* Test build only: filter 0 feeds partition 1, as a menu might leave it. */
    (void)cd_block_cmd_filter_connection_set(0x01u, 1u, 0u, 0u);
#endif
    /* Reset the CD block's filters, partitions and transfers: the BIOS or an
     * ODE menu (Satiator) leaves its own, and cd_block_sectors_read assumes
     * filter 0 feeds partition 0. The console-proven images that read the CD
     * (saturn/port at tag archive/hybrid-exp0100, saturn/sound_player) did this first. */
    if (cd_block_init() != 0) {
        /* It stops at the first command that fails. -1: not taken (block
         * busy with CMOK clear and nothing sent, a timeout, REJECT or WAIT).
         * -6 to -10: done, but libyaul's status check failed on the low
         * nibble of CR1 (the play repeat count). The selector reset (filter
         * n -> partition n) is the step that matters: send it until the
         * block takes it, each time after File Abort and End Data Transfer
         * as libyaul's init: the block refuses selector commands while a
         * file-system operation or a transfer runs. */
        do {
            cd_cmok_wait();
            (void)cd_block_cmd_file_abort();
            cd_cmok_wait();
            (void)cd_block_cmd_data_transfer_end();
            cd_cmok_wait();
        } while (cd_block_cmd_selector_reset(0xFCu, 0u) == -1);
    }
    /* Yaul's init sets standby 2; 0 is the drive's default spin-down, as SBL's CDC_CdInit(0, 0, ...).
     * libyaul's ESEL wait after a selector reset does not clear ESEL first, so
     * the reset may still run: send this until the block takes it (-1: WAIT). */
    do {
        cd_cmok_wait();
    } while (cd_block_cmd_cd_system_init(0) == -1);
    sat_hw_boot_mark(2u);
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    scu_ihr_guard();
    /* Streamed audio keeps the slave stopped (rule 6); SMPC commands go
     * before the per-VBlank INTBACK can collide with them (EXP-0034). */
    s_intback_paused = 1u;
    (void)smpc_smc_sshoff_call();
    info->sound_tries = sat_hw_sound_start(prog, prog_size);
    sat_hw_boot_mark(3u);

    dram_cart_init();
    info->cart_id = (uint32_t)dram_cart_id_get();
    info->extram_mb = info->cart_id == DRAM_CART_ID_4MIB ? 4u :
        info->cart_id == DRAM_CART_ID_1MIB ? 1u : 0u;
    info->cart_rw_ok = 0u;
    if (info->extram_mb != 0u) {
        volatile uint32_t *const area = (volatile uint32_t *)dram_cart_area_get();
        const uint32_t last = (uint32_t)dram_cart_size_get() / 4u - 1u;
        area[0] = 0x534A414Du;
        area[last] = 0xA5C3965Au;
        info->cart_rw_ok = area[0] == 0x534A414Du && area[last] == 0xA5C3965Au;
    }

    smpc_peripheral_init();
    s_intback_paused = 0u;
    vdp_sync_vblank_out_set(on_vblank_out, NULL);
    scu_ihr_guard();
    sat_hw_boot_mark(4u);
}

#ifdef SAT_BOOT_TRACE
void
sat_hw_boot_mark(unsigned stage)
{
    static const uint16_t k_colour[8] = {
        0x801Fu, 0x81FFu, 0x83FFu, 0x83E0u, 0xFFE0u, 0xFC00u, 0xFC1Fu, 0xFFFFu,
    };
    uint16_t colour = k_colour[(stage - 1u) & 7u];
    /* EXP-0101 H6: a repeat count in CR1's low nibble fails every libyaul
     * status check, and the directory read after this mark never ends.
     * Grey tells that hang apart from other reads that hang on blue. */
    if (stage == 6u && (MEMORY_READ(16, 0x25890018UL) & 0x000Fu) != 0u) {
        colour = 0xC210u;
    }
    MEMORY_WRITE(16, 0x25E7FFFEUL, colour); /* sat_video's backdrop word */
    MEMORY_WRITE(16, 0x25F800ACUL, 0x0003u); /* BKTAU: one colour at VRAM 0x7FFFE */
    MEMORY_WRITE(16, 0x25F800AEUL, 0xFFFFu); /* BKTAL */
    MEMORY_WRITE(16, 0x25F80000UL, 0x8000u); /* TVMD: display on, 320 x 224 */
}
#endif

uint16_t
sat_hw_frt(void)
{
    const uint32_t mask = cpu_intc_mask_get();
    cpu_intc_mask_set(15);
    const uint16_t now = cpu_frt_count_get();
    cpu_intc_mask_set(mask);
    return now;
}

void
sat_hw_teardown(void)
{
    intback_quiesce();
    vdp_sync_vblank_out_set(vblank_out_idle, NULL);
    smpc_smc_sndoff_call();
    scsp_silence();
    (void)smpc_smc_sshoff_call();
    cpu_intc_mask_set(15); /* SR = 0xF0 */
    MEMORY_WRITE(32, SCU_IMS, 0xFFFFFFFFu);
    /* No DMA may outlive the program that set it up: a level left enabled
     * (Yaul starts some on VBlank) keeps copying between the old program's
     * buffers after the switch, into the next program's memory (M0.2). */
    scu_dma_stop();
    cpu_dmac_stop();
    scu_ihr_unguard();
}
