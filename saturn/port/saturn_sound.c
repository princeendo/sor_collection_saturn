#include "saturn_sound.h"

#include <yaul.h>

#include "mdrt_profile.h"
#include "ym_scsp.h"

enum {
    SOUND_RAM = 0x25A00000UL,
    SCSP_REGS = 0x25B00000UL,
    FRAME_MCLK = 262 * 3420,  /* one NTSC Mega Drive frame */
    SAMPLE_MCLK = 7 * 144,    /* one YM2612 output sample */
};

/*
 * YM2612 samples in `mclk` master clocks: floor(mclk / SAMPLE_MCLK), exact
 * below four frames, by a multiply (one dmulu.l) instead of a library
 * division (EXP-0032).
 */
static inline uint32_t
ym_samples_in(uint32_t mclk)
{
    return (uint32_t)(((uint64_t)mclk * 4260881u) >> 32);
}

static ym_scsp_t s_ym;
/* YM2612 samples elapsed at the start of the next frame, and the remainder
 * in master clocks, so frames alternate 888 and 889 samples exactly. */
static uint32_t s_ym_sample;
static uint32_t s_ym_rem;

static void
io_reg16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SCSP_REGS + offset, value);
}

static uint16_t
io_ram_read16(void *ctx, uint32_t offset)
{
    (void)ctx;
    return MEMORY_READ(16, SOUND_RAM + offset);
}

static void
io_ram8(void *ctx, uint32_t offset, uint8_t value)
{
    (void)ctx;
    MEMORY_WRITE(8, SOUND_RAM + offset, value);
}

static void
io_ram16(void *ctx, uint32_t offset, uint16_t value)
{
    (void)ctx;
    MEMORY_WRITE(16, SOUND_RAM + offset, value);
}

/* One SCSP sample is 22.7 us; an FRT/128 tick is about 4.5 us. */
static void
io_wait_sample(void *ctx)
{
    (void)ctx;
    const uint16_t start = cpu_frt_count_get();
    while ((uint16_t)(cpu_frt_count_get() - start) < 7u) {
    }
}

static void
sound_write_body(void *ctx, uint8_t port, uint8_t value);

/* Profiled builds time each sound write (EXP-0034). */
static void
sound_write(void *ctx, uint8_t port, uint8_t value)
{
    MDRT_PROF_BEGIN(prof);
    sound_write_body(ctx, port, value);
    MDRT_PROF_END(prof, MDRT_PROF_SNDW);
}

static void
sound_write_body(void *ctx, uint8_t port, uint8_t value)
{
    const md_system_t *const sys = (const md_system_t *)ctx;
    if (port != MD_SOUND_DAC_REQUEST) {
        /* The frame's first write places its register changes (EXP-0031);
         * the time of the others is unused (EXP-0073). */
        if (!s_ym.batch_set) {
            const int64_t at = md_system_frame_mclk(sys);
            ym_scsp_at(&s_ym, s_ym_sample + ym_samples_in(at > 0 ? (uint32_t)at : 0u));
        }
        if (port < 4u) {
            ym_scsp_write(&s_ym, port, value);
        } else {
            ym_scsp_psg_write(&s_ym, value);
        }
        return;
    }
    /* The sound CPU plays the Z80 driver's sample (EXP-0033), from Z80 RAM
     * or a cached ROM bank (EXP-0054). */
    const int64_t at = md_system_frame_mclk(sys);
    const uint32_t in_frame = at > 0 ? (uint32_t)at : 0u;
    md_dac_play_t play;
    if (!md_dac_lookup(sys->zram, sys->rom, sys->rom_size, value, &play)) {
        play.len = 0u; /* stop */
    }
    if (value >= 0x81u) {
        /* The driver turns the DAC on for every sample, and centres
         * channel 6 for those that map the ROM window: the second game's
         * 68000 leaves both to it. */
        ym_scsp_at(&s_ym, s_ym_sample + ym_samples_in(in_frame));
        ym_scsp_reg(&s_ym, 0u, 0x2Bu, 0x80u);
        if (play.pan) {
            ym_scsp_reg(&s_ym, 1u, 0xB6u, 0xC0u);
        }
    }
    ym_scsp_dac_play(&s_ym, in_frame, play.data,
        play.bank == MD_DAC_LOCAL ? YM_SCSP_DAC_LOCAL : play.bank, play.ptr, play.len,
        play.delay);
}

/* The sequencer's "running" word, set once the sound CPU has started. */
enum { SEQ_RUNNING = 0x0F06, SEQ_MAGIC = 0x5351, START_TRIES = 4, START_WAIT_TICKS = 21000 };

unsigned
saturn_sound_start(void)
{
    const ym_scsp_io_t io = { io_reg16, io_ram_read16, io_ram8, io_ram16, io_wait_sample,
        NULL, (volatile uint8_t *)SOUND_RAM };
    for (unsigned tries = 1; tries <= START_TRIES; tries++) {
        smpc_smc_sndoff_call();
        ym_scsp_init(&s_ym, &io);
        /* The sound CPU runs the register sequencer ym_scsp_init loaded. */
        smpc_smc_sndon_call();
        const uint16_t start = cpu_frt_count_get();
        while ((uint16_t)(cpu_frt_count_get() - start) < START_WAIT_TICKS) {
            if (MEMORY_READ(16, SOUND_RAM + SEQ_RUNNING) == SEQ_MAGIC) {
                return tries;
            }
        }
    }
    return 0u;
}

void
saturn_sound_connect(md_system_t *sys)
{
    s_ym_sample = 0u;
    s_ym_rem = 0u;
    sys->sound_write = sound_write;
    sys->sound_ctx = sys;
}

void
saturn_sound_stop(void)
{
    smpc_smc_sndoff_call();
    for (unsigned slot = 0; slot < 32u; slot++) {
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u + 0x16u, 0u); /* no send */
        MEMORY_WRITE(16, SCSP_REGS + slot * 0x20u, 0u);         /* key off */
    }
    MEMORY_WRITE(16, SCSP_REGS, 0x1000u); /* KYONEX */
}

void
saturn_sound_status(uint16_t out[SATURN_SOUND_STATUS_WORDS])
{
    /* Running word, published time, register queue read and write, DAC
     * queue read and write (sound RAM 0x0F06, 0x0F04, 0x0F02, 0x0F00,
     * 0x0F0A, 0x0F08). */
    static const uint16_t k_at[SATURN_SOUND_STATUS_WORDS] = { 0x0F06, 0x0F04, 0x0F02, 0x0F00,
        0x0F0A, 0x0F08 };
    for (unsigned i = 0; i < SATURN_SOUND_STATUS_WORDS; i++) {
        out[i] = MEMORY_READ(16, SOUND_RAM + k_at[i]);
    }
}

void
saturn_sound_pacing(saturn_sound_pacing_t *out)
{
    out->clock = s_ym.scsp_now;
    out->waits = s_ym.seq_waits;
    out->dropped = s_ym.seq_dropped;
    out->jumps_fwd = s_ym.dac_jumps_fwd;
    out->jumps_back = s_ym.dac_jumps_back;
    out->underruns = s_ym.dac_underruns;
}

uint32_t
saturn_sound_cache_check(const md_system_t *sys, uint32_t *first)
{
    return ym_scsp_dac_cache_check(&s_ym, sys->rom, sys->rom_size, first);
}

void
saturn_sound_frame(md_system_t *sys)
{
    /* DAC samples come from the sound CPU's player: md_dac's writes are not
     * drained (EXP-0033). */
    (void)sys;
    /* FRAME_MCLK = 888 * SAMPLE_MCLK + 936 */
    s_ym_sample += 888u;
    s_ym_rem += FRAME_MCLK - 888u * SAMPLE_MCLK;
    if (s_ym_rem >= SAMPLE_MCLK) {
        s_ym_sample++;
        s_ym_rem -= SAMPLE_MCLK;
    }
    ym_scsp_flush(&s_ym, s_ym_sample);
}
