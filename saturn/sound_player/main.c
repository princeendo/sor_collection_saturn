/*
 * Saturn sound player for YM2612-to-SCSP translation (EXP-0029): plays a
 * sound window from the disc (SND.BIN, tools/audio/sound_window.py) through
 * src/audio/ym_scsp.c, one guest frame per VBlank, so the SCSP generates the
 * game's music and effects. The translation time of each frame is written
 * over backup RAM ("SPB1", FRT/128 ticks) for tools/audio/player_dump.py.
 *
 * As a console sound check (EXP-0034) it first plays a one-second tone
 * written straight to the SCSP by the SH-2, then shows the sound CPU's state
 * every half second while it plays: whether it runs, its published clock,
 * both queues and the raw slot monitor word it reads its clock from.
 */
#include <yaul.h>

#include <stdint.h>
#include <string.h>

#include "ym_scsp.h"

enum {
    LOW_WRAM = 0x00200000UL,
    LOW_WRAM_SIZE = 0x00100000UL,
    SOUND_RAM = 0x25A00000UL,
    SCSP_REGS = 0x25B00000UL,
    MAX_FRAMES = 4096,
    FRAME_MCLK = 262 * 3420,
    SAMPLE_MCLK = 7 * 144,
};

static volatile uint32_t g_vblanks;
static uint16_t s_ticks[MAX_FRAMES];
static ym_scsp_t s_ym;

static void on_vblank_in(void *ctx)
{
    (void)ctx;
    g_vblanks++;
}

static void io_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SCSP_REGS + offset, value);
}

static uint16_t io_ram_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    return MEMORY_READ(16, SOUND_RAM + offset);
}

static void io_ram8(void *ctx, uint32_t offset, uint8_t value)
{
    (void)ctx;
    MEMORY_WRITE(8, SOUND_RAM + offset, value);
}

static void io_ram16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SOUND_RAM + offset, value);
}

/* One SCSP sample is 22.7 us; an FRT/128 tick is about 4.5 us. */
static void io_wait_sample(void *ctx)
{
    (void)ctx;
    const uint16_t start = cpu_frt_count_get();
    while ((uint16_t)(cpu_frt_count_get() - start) < 7u) {
    }
}

static uint32_t load_window(void)
{
    static cdfs_filelist_entry_t entries[16];
    cdfs_filelist_t filelist;
    cdfs_filelist_default_init(&filelist, entries, 16);
    cdfs_filelist_root_read(&filelist);
    for (uint32_t i = 0; i < filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *entry = &filelist.entries[i];
        if (entry->type != CDFS_ENTRY_TYPE_FILE || strcmp(entry->name, "SND.BIN") != 0) {
            continue;
        }
        if (entry->size == 0u || entry->size > LOW_WRAM_SIZE ||
            cd_block_sectors_read(entry->starting_fad, (void *)LOW_WRAM, entry->size) != 0) {
            return 0u;
        }
        return (uint32_t)entry->size;
    }
    return 0u;
}

static uint32_t be32(const uint8_t *p)
{
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) | ((uint32_t)p[2] << 8) | p[3];
}

static void halt_with_color(color_rgb1555_t color)
{
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL), color);
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
}

static void wait_vblanks(uint32_t n)
{
    const uint32_t until = g_vblanks + n;
    while ((int32_t)(g_vblanks - until) < 0) {
    }
}

/* A 440 Hz square on slot 0, written straight to the SCSP by the SH-2. */
static void direct_tone(void)
{
    for (unsigned i = 0; i < 32u; i++) {
        MEMORY_WRITE(16, SOUND_RAM + 0x8000u + 2u * i, i < 16u ? 0x5000u : 0xB000u);
    }
    MEMORY_WRITE(16, SCSP_REGS + 0x400u, 0x020Fu);          /* 4 Mbit, volume 15 */
    MEMORY_WRITE(16, SCSP_REGS + 0x02u, 0x8000u);           /* SA */
    MEMORY_WRITE(16, SCSP_REGS + 0x04u, 0u);                /* LSA */
    MEMORY_WRITE(16, SCSP_REGS + 0x06u, 32u);               /* LEA */
    MEMORY_WRITE(16, SCSP_REGS + 0x08u, 0x001Fu);           /* AR 31 */
    MEMORY_WRITE(16, SCSP_REGS + 0x0Au, 0x001Fu);           /* RR 31 */
    MEMORY_WRITE(16, SCSP_REGS + 0x0Cu, 0x0000u);           /* TL 0 */
    MEMORY_WRITE(16, SCSP_REGS + 0x0Eu, 0u);                /* no modulation */
    MEMORY_WRITE(16, SCSP_REGS + 0x10u, (0xEu << 11) | 284u); /* OCT -2: 440 Hz */
    MEMORY_WRITE(16, SCSP_REGS + 0x16u, 7u << 13);          /* DISDL 7, centre */
    MEMORY_WRITE(16, SCSP_REGS + 0x00u, 0x1000u | 0x0800u | 0x0020u); /* key on */
    wait_vblanks(60u);
    MEMORY_WRITE(16, SCSP_REGS + 0x00u, 0x1000u | 0x0020u); /* key off */
    wait_vblanks(15u);
}

static void show_status(uint32_t frame)
{
    dbgio_printf("\x1B[H\x1B[2J\n  SOUND CHECK  FRAME %u\n\n"
                 "  RUNNING %04X\n  NOW     %04X\n  REG Q   %03X/%03X\n"
                 "  DAC Q   %02X/%02X\n  MONITOR %04X\n  DROPPED %u\n",
        (unsigned)frame, MEMORY_READ(16, SOUND_RAM + 0x0F06u), MEMORY_READ(16, SOUND_RAM + 0x0F04u),
        MEMORY_READ(16, SOUND_RAM + 0x0F02u), MEMORY_READ(16, SOUND_RAM + 0x0F00u),
        MEMORY_READ(16, SOUND_RAM + 0x0F0Au), MEMORY_READ(16, SOUND_RAM + 0x0F08u),
        MEMORY_READ(16, SCSP_REGS + 0x408u), (unsigned)s_ym.seq_dropped);
    dbgio_flush();
    vdp2_sync();
}

/*
 * Measurements of the sound CPU on the console (EXP-0034): its main loop
 * passes and published clock over 60 VBlanks while idle, then while it
 * decodes a synthetic DAC sample (delay 1, as the game's busiest), timed by
 * the FRT. 68000 cycles per decoded write: FRT/128 ticks x 11,289,600 /
 * 209,816 (3,507 ticks a 59.83 Hz refresh).
 */
static uint8_t s_zram[0x2000];

static uint16_t sound_ram16(uint32_t offset)
{
    return MEMORY_READ(16, SOUND_RAM + offset);
}

static void measure(uint32_t *ym_end)
{
    wait_vblanks(30u);
    uint16_t loops = sound_ram16(0x0F0Cu);
    uint16_t now = sound_ram16(0x0F04u);
    wait_vblanks(60u);
    const unsigned idle_loops = (uint16_t)(sound_ram16(0x0F0Cu) - loops);
    const unsigned idle_now = (uint16_t)(sound_ram16(0x0F04u) - now);

    /* A sample at 0x0400: repeats of 4, small deltas, few zero nibbles. */
    uint8_t *const table = s_zram + 0x0400u;
    table[0] = 4u;
    for (unsigned n = 1; n < 16u; n++) {
        table[n] = (uint8_t)(n < 8u ? n * 5u : 256u - (n - 7u) * 5u);
    }
    uint32_t seed = 7u;
    for (unsigned i = 16; i < 16u + 6000u; i++) {
        seed = seed * 1103515245u + 12345u;
        table[i] = (uint8_t)((seed >> 16) | 0x11u);
    }
    ym_scsp_dac_play(&s_ym, 0u, s_zram, YM_SCSP_DAC_LOCAL, 0x0400u, 16u + 6000u, 1u);
    const uint16_t pos = sound_ram16(0x0F42u);
    loops = sound_ram16(0x0F0Cu);
    now = sound_ram16(0x0F04u);
    const uint16_t t0 = cpu_frt_count_get();
    uint32_t ticks = 0u;
    uint16_t last = t0;
    *ym_end += 8u * 889u; /* about 5,900 ring samples, 2,300 writes */
    ym_scsp_flush(&s_ym, *ym_end);
    while (sound_ram16(0x0F0Au) != sound_ram16(0x0F08u) && ticks < 4u * 209816u) {
        const uint16_t t = cpu_frt_count_get();
        ticks += (uint16_t)(t - last);
        last = t;
    }
    const unsigned busy_loops = (uint16_t)(sound_ram16(0x0F0Cu) - loops);
    const unsigned busy_now = (uint16_t)(sound_ram16(0x0F04u) - now);
    const unsigned bytes = (uint16_t)(sound_ram16(0x0F42u) - pos);
    const unsigned writes = 2u * bytes;
    const uint32_t true_samples = (uint32_t)(((uint64_t)ticks * 44100u) / 209816u);
    dbgio_printf("\x1B[H\x1B[2J\n  SOUND CPU MEASURED\n\n"
                 "  IDLE, 60 VBLANKS\n  LOOPS %u\n  CLOCK %u\n  (TRUE 44225)\n\n"
                 "  DECODING\n  WRITES %u\n  TICKS %lu\n  CYC/WRITE %lu\n"
                 "  LOOPS %u\n  CLOCK %u\n  TRUE %lu\n",
        idle_loops, idle_now, writes, (unsigned long)ticks,
        (unsigned long)(writes != 0u ? ((uint64_t)ticks * 11289600u / 209816u) / writes : 0u),
        busy_loops, busy_now, (unsigned long)true_samples);
    dbgio_flush();
    vdp2_sync();
}

static void dump(uint32_t frames)
{
    volatile uint8_t *const bup = (volatile uint8_t *)0x00180001UL;
    uint32_t at = 0u;
    static const uint8_t k_magic[4] = { 'S', 'P', 'B', '1' };
    for (unsigned i = 0; i < 4u; i++) {
        bup[2u * at++] = k_magic[i];
    }
    bup[2u * at++] = (uint8_t)(frames >> 8);
    bup[2u * at++] = (uint8_t)frames;
    for (uint32_t f = 0; f < frames; f++) {
        bup[2u * at++] = (uint8_t)(s_ticks[f] >> 8);
        bup[2u * at++] = (uint8_t)s_ticks[f];
    }
}

void user_init(void)
{
    cd_block_init();
    cpu_frt_init(CPU_FRT_CLOCK_DIV_128);
    vdp_sync_vblank_in_set(on_vblank_in, NULL);
    vdp2_tvmd_display_res_set(VDP2_TVMD_INTERLACE_NONE, VDP2_TVMD_HORZ_NORMAL_A,
        VDP2_TVMD_VERT_224);
    vdp2_scrn_back_color_set(VDP2_VRAM_ADDR(VDP2_VRAM_BANK_B1, 0x1FFFEUL),
        COLOR_RGB1555(1, 0, 8, 0));
    vdp2_tvmd_display_set();
}

int main(void)
{
    const uint32_t bytes = load_window();
    if (bytes < 20u) {
        halt_with_color(COLOR_RGB1555(1, 24, 12, 0)); /* orange: SND.BIN unreadable */
    }
    const uint8_t *const window = (const uint8_t *)LOW_WRAM;
    if (memcmp(window, "SND1", 4) != 0) {
        halt_with_color(COLOR_RGB1555(1, 24, 0, 24)); /* magenta: not a sound window */
    }
    uint32_t frames = be32(window + 8) - be32(window + 4) + 1u;
    const uint32_t count = be32(window + 12) + be32(window + 16);
    const uint8_t *const records = window + 20;
    if (frames > MAX_FRAMES) {
        frames = MAX_FRAMES;
    }

    dbgio_init();
    dbgio_dev_default_init(DBGIO_DEV_VDP2_ASYNC);
    dbgio_dev_font_load();
    dbgio_printf("\x1B[H\x1B[2J\n  SOUND CHECK\n\n  DIRECT TONE: 1 S\n");
    dbgio_flush();
    vdp2_sync();
    smpc_smc_sndoff_call();
    direct_tone();
    smpc_smc_sndoff_call();
    const ym_scsp_io_t io = { io_reg16, io_ram_read16, io_ram8, io_ram16, io_wait_sample, NULL,
        (volatile uint8_t *)SOUND_RAM };
    ym_scsp_init(&s_ym, &io);
    smpc_smc_sndon_call(); /* the register sequencer (EXP-0031) */

    /* Start on a VBlank, then one guest frame per VBlank. */
    uint32_t next = 0u;
    uint32_t vb = g_vblanks;
    while (g_vblanks == vb) {
    }
    for (uint32_t f = 0; f < frames; f++) {
        const uint32_t end = (uint32_t)(((uint64_t)(f + 1u) * FRAME_MCLK) / SAMPLE_MCLK);
        const uint16_t t0 = cpu_frt_count_get();
        while (next < count) {
            const uint32_t rec = be32(records + 4u * next);
            const uint32_t index = rec >> 12;
            if (index >= end) {
                break;
            }
            const uint8_t port = (uint8_t)((rec >> 8) & 7u);
            const uint8_t value = (uint8_t)rec;
            if (port < 5u) {
                ym_scsp_at(&s_ym, index);
            }
            if (port < 4u) {
                ym_scsp_write(&s_ym, port, value);
            } else if (port == 4u) {
                ym_scsp_psg_write(&s_ym, value);
            } else {
                ym_scsp_dac(&s_ym, index, value);
            }
            next++;
        }
        ym_scsp_flush(&s_ym, end);
        s_ticks[f] = (uint16_t)(cpu_frt_count_get() - t0);
        if (f % 30u == 0u) {
            show_status(f);
        }
        vb = g_vblanks;
        while (g_vblanks == vb) {
        }
    }

    {
        uint32_t ym_end = (uint32_t)(((uint64_t)frames * FRAME_MCLK) / SAMPLE_MCLK);
        measure(&ym_end);
    }

    /* Silence: stop the sequencer, then all keys off, DAC and PSG sends off. */
    smpc_smc_sndoff_call();
    for (unsigned slot = 0; slot < 32u; slot++) {
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u + 0x16u, 0u);
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u, 0u);
    }
    MEMORY_WRITE(16, SCSP_REGS, 0x1000u);
    dump(frames);

    uint32_t sum = 0u;
    uint32_t peak = 0u;
    for (uint32_t f = 0; f < frames; f++) {
        sum += s_ticks[f];
        if (s_ticks[f] > peak) {
            peak = s_ticks[f];
        }
    }
    dbgio_printf("\n  YM2612 ON SCSP  %u FRAMES\n  FRT /128 TICKS (3507/REFRESH)\n\n"
                 "  MEAN %5u\n  PEAK %5u\n  DONE\n",
        (unsigned)frames, (unsigned)(sum / frames), (unsigned)peak);
    dbgio_flush();
    for (;;) {
        vdp2_sync();
        vdp2_sync_wait();
    }
    return 0;
}
