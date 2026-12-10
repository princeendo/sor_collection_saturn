#include "ym_scsp.h"

#include <string.h>

/* Sound RAM layout. */
enum {
    SINE_OFFSET = 0x01000,   /* 1,024 16-bit samples */
    SINE_SAMPLES = 1024,
    SQUARE_OFFSET = 0x01800, /* 32 16-bit samples */
    SQUARE_SAMPLES = 32,
    /* YM_SCSP_DAC_RING 8-bit samples, then as much again that the sound
     * CPU may write past its end before wrapping them (EXP-0033). */
    DAC_OFFSET = 0x16000,
    /* The SN76489 white noise sequence (16-bit shift register, taps 0 and
     * 3, from 0x8000), one 8-bit sample per shift, and periodic noise. */
    NOISE_OFFSET = 0x03000,
    NOISE_SAMPLES = 57337,
    PERIODIC_OFFSET = 0x01900,
    PERIODIC_SAMPLES = 16,
    /*
     * The DAC ring is filled about DAC_LEAD samples ahead of playback,
     * measured at each flush, which puts a frame's sound about a refresh
     * after its picture is due. Its average is steered back by up to
     * DAC_NUDGE samples a frame (EXP-0031). Below DAC_MIN_LEAD the frame's
     * data was late: the timeline jumps forward to DAC_RESUME_LEAD. Above
     * DAC_MAX_LEAD, near the ring's size, it jumps back.
     *
     * EXP-0089: with step-ahead pacing (EXP-0087) slow frames are not
     * followed by a burst of catch-up frames, so the timeline resumes at
     * the full lead (it was 900, to leave room for the burst) and the
     * steering may move 32 samples a frame (it was 8): a run of slow frames
     * then costs a few small shifts instead of a jump every refresh or two.
     */
    DAC_LEAD = 1800,
    DAC_MIN_LEAD = 400,
    DAC_RESUME_LEAD = 1800,
    DAC_MAX_LEAD = 3300,
    DAC_NUDGE = 32,
    /* The sound CPU's register sequencer (tools/audio/scsp_seq68k.py). */
    SEQ_ORIGIN = 0x00400,   /* program; vectors below it */
    SEQ_STACK = 0x00E00,
    SEQ_CONTROL = 0x00F00,  /* write index, read index, samples now, magic */
    SEQ_QUEUE = 0x11000,    /* entries: time (32 bits), offset, value */
    SEQ_ENTRIES = 1024,
    SEQ_DELAY = 0xFFFF,     /* offset of a busy-wait entry */
    /*
     * The sound CPU's DAC sample player (EXP-0033) takes 16-byte entries:
     * op, argument, three words, then a time (16.16 ring samples, or a
     * signed sample count for a shift). It decodes the Z80 driver's samples
     * from an image of Z80 RAM, keeping its state at SEQ_DAC_STATE.
     */
    SEQ_DAC_QUEUE = 0x13000,
    SEQ_DAC_ENTRIES = 256,
    SEQ_DAC_MIRROR = 0x14000,
    SEQ_DAC_BANKS = 0x20000, /* YM_SCSP_DAC_BANKS images of 32 KiB */
    SEQ_DAC_STATE = 0x00F40,
    SEQ_DAC_WRITE = SEQ_CONTROL + 8,
    SEQ_DAC_READ = SEQ_CONTROL + 10,
    SEQ_DAC_FILLED = SEQ_DAC_STATE + 16,
    /* The sound CPU's underrun guard (EXP-0090): its fill count, and the
     * lead in samples below which it fills the ring with the held value. */
    SEQ_GUARDS = SEQ_CONTROL + 14,
    SEQ_GUARD_MIN = SEQ_CONTROL + 16,
    DAC_GUARD_MIN = 64,
    SEQ_CONTROL_SIZE = 0xC0,
    /* Fill the ring with the decoded samples up to the time. */
    DAC_RELEASE = 1,
    /* Play a sample (argument 1; words: delta table and end offsets, delay;
     * the long after the time: the sound RAM address they count from) or
     * stop (argument 0), as requested at the time. */
    DAC_PLAY = 2,
    /* Move the timeline by the signed count; back overwrites unplayed
     * samples. */
    DAC_SHIFT = 3,
    /* Output the argument from the time (samples not from the player). */
    DAC_VALUE = 5,
    /* Master clocks to 16.16 ring samples: 2^24 * 65,536 * 44,100 /
     * (1,008 * 53,267). */
    DAC_MCLK_TO_RING_Q24 = 903066321,
    /* Loop iterations (10 cycles each at 11.3 MHz) for a key-off to take
     * effect before the key-on: over one SCSP sample (256 cycles). */
    SEQ_KEY_DELAY = 40,
    /*
     * Wait at most this many samples a frame, in all, for queue space
     * before dropping entries (EXP-0065: 4,096 a frame was the "hang" when
     * the queue stalled). The queues hold two or more frames ahead, so a
     * full one means the sound CPU is not draining it.
     */
    SEQ_WAIT_SAMPLES = 64,
};

/*
 * The Z80 RAM bytes the sound CPU has (ym_scsp_dac_play): outside
 * ym_scsp_t so that a program that never plays a Z80 sample (SoR2's
 * Streamed live effects) links without its 8 KiB.
 * shortcut: one copy for the one Synthesized instance every user has; make it per instance if two ever run at once.
 */
static uint8_t s_zram_sent[YM_SCSP_ZRAM];

static const uint8_t k_seq68k[] = {
#include "scsp_seq68k.inc"
};

/* Slot assignments. */
enum {
    DAC_SLOT = 24,
    PSG_SLOT = 25,  /* 25-27 tones, 28 noise */
    CLOCK_SLOT = 29, /* silent: its monitored address measures SCSP time */
    ZERO_SLOT = 30, /* never written to the sound stack: a zero FM input */
};

/* Slot register word offsets (bytes within the slot's 32-byte block). */
enum {
    R_CTRL = 0x00, R_SA = 0x02, R_LSA = 0x04, R_LEA = 0x06, R_EG1 = 0x08, R_EG2 = 0x0A,
    R_TL = 0x0C, R_MOD = 0x0E, R_PITCH = 0x10, R_LFO = 0x12, R_ISEL = 0x14, R_MIX = 0x16,
};

enum {
    CTRL_KEY_EXECUTE = 1u << 12,
    CTRL_KEY_ON = 1u << 11,
    CTRL_LOOP = 1u << 5,
    CTRL_PCM8 = 1u << 4,
    PITCH_SHORT_WAVE = 1u << 15,
    MASTER_CONTROL = 0x400,
    DSP_MPRO = 0x800,          /* DSP program: 128 steps of four words */
    DSP_MPRO_WORDS = 512,
    SLOT_MONITOR = 0x408,      /* MSLC in bits 15-11; CA (address >> 12) in 10-7 */
    EG_BYPASS = 1u << 15,
    /* Direct send level for every voice (7 is unity, each step -6 dB). */
    FM_LEVEL = 5,
    DAC_LEVEL = 5,
    PSG_LEVEL = 5,
    /* YM2612 output rate and the SCSP's. */
    YM_RATE_NUM = 53267,
    SCSP_RATE = 44100,
};

/* ymfm's algorithm table: inputs of O2, O3, O4 (0 none, 1-3 one operator,
 * 5 O1+O2, 6 O1+O3, 7 O2+O3) and which of O1, O2, O3 are outputs. */
static const uint8_t k_alg_in[8][3] = {
    { 1, 2, 3 }, { 0, 5, 3 }, { 0, 2, 6 }, { 1, 0, 7 },
    { 1, 0, 3 }, { 1, 1, 1 }, { 1, 0, 0 }, { 0, 0, 0 },
};
static const uint8_t k_alg_out[8] = { 0x8, 0x8, 0x8, 0x8, 0xA, 0xE, 0xE, 0xF };

/* Register offset of operator O1..O4 within a channel's block. */
static const uint8_t k_op_reg[4] = { 0x0, 0x8, 0x4, 0xC };

/* ymfm's detune table. */
static const uint8_t k_detune[32][4] = {
    { 0, 0, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 1, 2 }, { 0, 0, 1, 2 },
    { 0, 1, 2, 2 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3 }, { 0, 1, 2, 3 },
    { 0, 1, 2, 4 }, { 0, 1, 3, 4 }, { 0, 1, 3, 4 }, { 0, 1, 3, 5 },
    { 0, 2, 4, 5 }, { 0, 2, 4, 6 }, { 0, 2, 4, 6 }, { 0, 2, 5, 7 },
    { 0, 2, 5, 8 }, { 0, 3, 6, 8 }, { 0, 3, 6, 9 }, { 0, 3, 7, 10 },
    { 0, 4, 8, 11 }, { 0, 4, 8, 12 }, { 0, 4, 9, 13 }, { 0, 5, 10, 14 },
    { 0, 5, 11, 16 }, { 0, 6, 12, 17 }, { 0, 6, 13, 19 }, { 0, 7, 14, 20 },
    { 0, 8, 16, 22 }, { 0, 8, 16, 22 }, { 0, 8, 16, 22 }, { 0, 8, 16, 22 },
};

/* PSG attenuation (2 dB steps) as SCSP total level (0.375 dB steps), less
 * 3 dB, set against the reference mix (EXP-0029). */
enum { PSG_TL_OFFSET = 8 };
static const uint8_t k_psg_tl[16] = {
    0 + PSG_TL_OFFSET, 5 + PSG_TL_OFFSET, 11 + PSG_TL_OFFSET, 16 + PSG_TL_OFFSET,
    21 + PSG_TL_OFFSET, 27 + PSG_TL_OFFSET, 32 + PSG_TL_OFFSET, 37 + PSG_TL_OFFSET,
    43 + PSG_TL_OFFSET, 48 + PSG_TL_OFFSET, 53 + PSG_TL_OFFSET, 59 + PSG_TL_OFFSET,
    64 + PSG_TL_OFFSET, 69 + PSG_TL_OFFSET, 75 + PSG_TL_OFFSET, 255,
};

/* Integer sine for the wave table (no libm on the SH-2 side): a 5th-order
 * odd polynomial for sin(pi/2 x) on the quarter wave, folded. */
static int32_t sine_q15(uint32_t index, uint32_t samples)
{
    const uint32_t quarter = samples / 4u;
    uint32_t i = index % samples;
    int32_t sign = 1;
    if (i >= samples / 2u) {
        i -= samples / 2u;
        sign = -1;
    }
    if (i > quarter) {
        i = samples / 2u - i;
    }
    /* x in [0, 1] as Q15 of the quarter wave; sin(pi/2 x). */
    const int64_t x = ((int64_t)i << 15) / quarter;
    const int64_t x2 = (x * x) >> 15;
    /* sin(pi/2 x) ~= x (1.5707963 - x^2 (0.6459640 - x^2 0.0796926)) */
    const int64_t c1 = 51472; /* 1.5707963 * 32768 */
    const int64_t c3 = 21167; /* 0.6459640 * 32768 */
    const int64_t c5 = 2611;  /* 0.0796926 * 32768 */
    const int64_t inner = c3 - ((x2 * c5) >> 15);
    const int64_t mid = c1 - ((x2 * inner) >> 15);
    int64_t y = (x * mid) >> 15;
    if (y > 32767) {
        y = 32767;
    }
    return sign * (int32_t)y;
}

/* Make queued register writes and DAC events visible to the sound CPU. */
static void seq_commit(ym_scsp_t *s)
{
    s->io.ram16(s->io.ctx, SEQ_CONTROL, s->seq_write);
    s->io.ram16(s->io.ctx, SEQ_DAC_WRITE, s->dac_write);
}

/*
 * A queue looked full: its next write index is `next` and the sound CPU
 * keeps its read position at `read_offset`. Commit and wait for it to
 * drain, within what is left of the frame's wait; false, dropping the
 * entry, if it does not. Out of line: it is rare.
 */
__attribute__((noinline)) static bool seq_room(ym_scsp_t *s, uint16_t next, uint16_t *read,
    uint32_t read_offset)
{
    *read = s->io.ram_read16(s->io.ctx, read_offset);
    if (next == *read && s->seq_wait_left != 0u) {
        s->seq_waits++;
        seq_commit(s);
        while (s->seq_wait_left != 0u && next == *read) {
            s->seq_wait_left--;
            s->io.wait_sample(s->io.ctx);
            *read = s->io.ram_read16(s->io.ctx, read_offset);
        }
    }
    if (next == *read) {
        s->seq_dropped++;
        s->seq_resync = true;
        return false;
    }
    return true;
}

/* Queue one timed register write (or busy-wait) for the sound CPU. */
static void seq_push(ym_scsp_t *s, uint16_t offset, uint16_t value)
{
    const uint16_t next = (uint16_t)((s->seq_write + 1u) & (SEQ_ENTRIES - 1u));
    if (next == s->seq_read && !seq_room(s, next, &s->seq_read, SEQ_CONTROL + 2u)) {
        return;
    }
    const uint32_t at = SEQ_QUEUE + 8u * s->seq_write;
    s->io.ram16(s->io.ctx, at, (uint16_t)(s->seq_time >> 16));
    s->io.ram16(s->io.ctx, at + 2u, (uint16_t)s->seq_time);
    s->io.ram16(s->io.ctx, at + 4u, offset);
    s->io.ram16(s->io.ctx, at + 6u, value);
    s->seq_write = next;
}

static void reg_out(ym_scsp_t *s, uint32_t offset, uint16_t value)
{
    if (s->seq_running) {
        seq_push(s, (uint16_t)offset, value);
    } else {
        s->io.reg16(s->io.ctx, offset, value);
    }
}

/*
 * Entries were dropped, so the SCSP may lack settings the slot copies
 * hold: once the register queue has room for them all, queue every slot's
 * registers again (key settings first, then the key execute, which only
 * changes slots whose key setting changed). Out of line: it is rare.
 */
__attribute__((noinline)) static void seq_resend(ym_scsp_t *s)
{
    enum { SLOTS = CLOCK_SLOT, WORDS = SLOTS * 12u + 1u };
    const uint16_t read = s->io.ram_read16(s->io.ctx, SEQ_CONTROL + 2u);
    const uint16_t used = (uint16_t)((s->seq_write - read) & (SEQ_ENTRIES - 1u));
    if (SEQ_ENTRIES - 1u - used < WORDS) {
        return; /* still not draining: try at the next frame */
    }
    s->seq_resync = false;
    for (unsigned slot = 0; slot < SLOTS; slot++) {
        for (unsigned word = 0; word < 12u; word++) {
            seq_push(s, (uint16_t)(slot * 0x20u + 2u * word),
                (uint16_t)(s->slot[slot][word] & ~CTRL_KEY_EXECUTE));
        }
    }
    seq_push(s, R_CTRL, (uint16_t)(s->slot[0][0] | CTRL_KEY_EXECUTE));
}

/* Out of line: inlined at every call it costs High WRAM (EXP-0031). */
__attribute__((noinline)) static void reg_write(ym_scsp_t *s, unsigned slot, unsigned reg, uint16_t value)
{
    if (s->slot[slot][reg >> 1] == value) {
        return;
    }
    s->slot[slot][reg >> 1] = value;
    reg_out(s, slot * 0x20u + reg, value);
}

/* Out of line: inlined at every call it costs High WRAM (EXP-0031). */
__attribute__((noinline)) static void reg_force(ym_scsp_t *s, unsigned slot, unsigned reg, uint16_t value)
{
    s->slot[slot][reg >> 1] = value;
    reg_out(s, slot * 0x20u + reg, value);
}

/* SCSP OCT and FNS that advance num / den wave samples per SCSP sample:
 * 2^OCT * (1024 + FNS) / 1024, OCT clamped to -8..7. */
static void ratio_pitch(uint64_t num, uint64_t den, int *oct, unsigned *fns)
{
    if (num == 0u) {
        *oct = -8;
        *fns = 0u;
        return;
    }
    int o = 7;
    /* Smallest octave with num < den * 2^(o+1); clamp to -8..7. */
    while (o > -8 && (num << 8) < (den << (o + 8))) {
        o--;
    }
    const uint64_t q = (num << 18) / (den << (o + 8));
    uint64_t f = q < 1024u ? 0u : q - 1024u; /* below the lowest octave: 0 */
    if (f > 1023u) {
        f = 1023u; /* above the top octave */
    }
    *oct = o;
    *fns = (unsigned)f;
}

void ym_scsp_pitch(uint32_t phase_step, int *oct, unsigned *fns)
{
    /* On the 1,024-sample sine: step * 53,267 * 1,024 / (2^20 * 44,100)
     * wave samples per SCSP sample. */
    ratio_pitch((uint64_t)phase_step * YM_RATE_NUM, (uint64_t)1024u * SCSP_RATE, oct, fns);
}

unsigned ym_scsp_rate(unsigned ym_rate)
{
    if (ym_rate == 0u) {
        return 0u;
    }
    /* The SCSP envelope runs at 44.1 kHz, the YM2612's at 53,267 / 3 Hz:
     * equal speed is SCSP rate = YM rate / 2 - 0.625; round down. */
    unsigned r = (ym_rate - 1u) >> 1;
    if (r < 1u) {
        r = 1u;
    }
    return r > 31u ? 31u : r;
}

/*
 * YM2612 LFO on the SCSP's per-slot LFO (EXP-0054): the nearest SCSP rate
 * (LFOF) to each YM rate (3.98, 5.56, 6.02, 6.37, 6.88, 9.63, 48.1, 72.2 Hz),
 * the nearest pitch depth (PLFOS: 7, 13.5, 27, 55, 112 cents) to each FMS
 * (3.4, 6.7, 10, 14, 20, 40, 80 cents) and amplitude depth (ALFOS: 1.5, 6,
 * 12 dB) to each AMS (1.4, 5.9, 11.8 dB), on a ratio scale. SCSP steps from
 * MAME's scsp.cpp (LFOFreq, PSCALE, ASCALE). The YM2612's LFO is one shared
 * triangle; each SCSP slot runs its own.
 */
static const uint8_t k_lfo_rate[8] = { 18, 20, 20, 20, 21, 22, 28, 30 };
static const uint8_t k_lfo_pm[8] = { 0, 1, 1, 2, 2, 3, 4, 5 };
static const uint8_t k_lfo_am[4] = { 0, 3, 5, 6 };
enum { LFO_TRIANGLE = 2 };

static uint16_t lfo_word(const ym_scsp_t *s, uint8_t pan_ams_fms, bool am_on)
{
    const uint8_t lfo = s->regs[0][0x22];
    if ((lfo & 0x08u) == 0u) {
        return 0u;
    }
    const unsigned pm = k_lfo_pm[pan_ams_fms & 7u];
    const unsigned am = am_on ? k_lfo_am[(pan_ams_fms >> 4) & 3u] : 0u;
    if (pm == 0u && am == 0u) {
        return 0u;
    }
    return (uint16_t)(((unsigned)k_lfo_rate[lfo & 7u] << 10) |
        (pm != 0u ? (LFO_TRIANGLE << 8) | (pm << 5) : 0u) |
        (am != 0u ? (LFO_TRIANGLE << 3) | am : 0u));
}

static unsigned slot_of(unsigned stage, unsigned ch)
{
    return stage * 6u + ch;
}

/* Sound stack select for `slot` reading slot `src`'s newest output. */
static unsigned stack_select(unsigned slot, unsigned src)
{
    if (src + 5u <= slot) {
        return (src - slot) & 0x3Fu;          /* this sample */
    }
    return (src + 32u - slot) & 0x3Fu;        /* previous sample */
}

static uint16_t pitch_word(uint32_t phase_step)
{
    int oct;
    unsigned fns;
    ym_scsp_pitch(phase_step, &oct, &fns);
    return (uint16_t)(PITCH_SHORT_WAVE | (((unsigned)oct & 0xFu) << 11) | fns);
}

static uint16_t block_fnum_for(const ym_scsp_t *s, unsigned ch, unsigned op)
{
    /* Channel 3 special mode: O1, O2, O3 take their own frequencies. */
    if (ch == 2u && (s->regs[0][0x27] & 0x40u) != 0u && op < 3u) {
        static const uint8_t k_index[3] = { 1, 2, 0 };
        return s->ch3_block_fnum[k_index[op]];
    }
    return s->block_fnum[ch];
}

/* Recompute one channel's four slots (not their key state). */
static void update_channel(ym_scsp_t *s, unsigned ch)
{
    const unsigned part = ch / 3u;
    const unsigned c = ch % 3u;
    const uint8_t *r = s->regs[part];
    const unsigned alg = r[0xB0 + c] & 7u;
    const unsigned fb = (r[0xB0 + c] >> 3) & 7u;
    const uint8_t pan = r[0xB4 + c];
    const bool muted = ch == 5u && s->dac_enable;
    /* The DAC is mixed through channel 6's panning, as on the YM2612. */
    unsigned dipan = 0u;
    unsigned level = FM_LEVEL;
    if ((pan & 0xC0u) == 0x80u) {
        dipan = 0x1Fu; /* left only */
    } else if ((pan & 0xC0u) == 0x40u) {
        dipan = 0x0Fu; /* right only */
    } else if ((pan & 0xC0u) == 0u) {
        level = 0u;
    }
    if (muted) {
        level = 0u;
    }
    if (ch == 5u) {
        /* The DAC replaces channel 6 while register $2B has it on. */
        const unsigned dac_level = (pan & 0xC0u) != 0u ? DAC_LEVEL : 0u;
        reg_write(s, DAC_SLOT, R_MIX,
            s->dac_enable ? (uint16_t)((dac_level << 13) | (dipan << 8)) : 0u);
    }

    for (unsigned op = 0; op < 4u; op++) {
        const unsigned slot = slot_of(op, ch);
        const unsigned base = k_op_reg[op] + c;
        const uint16_t bf = block_fnum_for(s, ch, op);
        /* ymfm keycode, detune, multiple and phase step. */
        unsigned keycode = ((bf >> 10) & 0xFu) << 1;
        keycode |= (0xFE80u >> ((bf >> 7) & 0xFu)) & 1u;
        const unsigned dt = (r[0x30 + base] >> 4) & 7u;
        int32_t detune = k_detune[keycode][dt & 3u];
        if ((dt & 4u) != 0u) {
            detune = -detune;
        }
        unsigned mult = (r[0x30 + base] & 0xFu) * 2u;
        if (mult == 0u) {
            mult = 1u;
        }
        const uint32_t fnum = ((uint32_t)bf & 0x7FFu) << 1;
        const uint32_t block = (bf >> 11) & 7u;
        uint32_t step = (fnum << block) >> 2;
        step = (uint32_t)((int32_t)step + detune) & 0x1FFFFu;
        step = (step * mult) >> 1;

        /* Envelope. */
        const unsigned ksr = keycode >> (((r[0x50 + base] >> 6) & 3u) ^ 3u);
        const unsigned ar = r[0x50 + base] & 0x1Fu;
        const unsigned d1r = r[0x60 + base] & 0x1Fu;
        const unsigned d2r = r[0x70 + base] & 0x1Fu;
        const unsigned rr = r[0x80 + base] & 0x0Fu;
        unsigned sl = (r[0x80 + base] >> 4) & 0x0Fu;
        if (sl == 15u) {
            sl = 31u;
        }
        unsigned eff[4];
        const unsigned raw[4] = { ar * 2u, d1r * 2u, d2r * 2u, rr * 4u + 2u };
        for (unsigned k = 0; k < 4u; k++) {
            unsigned e = (k < 3u && raw[k] == 0u) ? 0u : raw[k] + ksr;
            eff[k] = ym_scsp_rate(e > 63u ? 63u : e);
        }
        reg_write(s, slot, R_EG1, (uint16_t)((eff[2] << 11) | (eff[1] << 6) | eff[0]));
        reg_write(s, slot, R_EG2, (uint16_t)((0xFu << 10) | (sl << 5) | eff[3]));
        reg_write(s, slot, R_TL, (uint16_t)((r[0x40 + base] & 0x7Fu) * 2u));
        reg_write(s, slot, R_LFO, lfo_word(s, pan, (r[0x60 + base] & 0x80u) != 0u));

        /* Modulation inputs. */
        unsigned mdl = 0u;
        unsigned x = (ZERO_SLOT - slot) & 0x3Fu;
        unsigned y = x;
        if (op == 0u) {
            if (fb != 0u) {
                mdl = fb + 4u;
                x = 32u; /* own previous output */
                y = 0u;  /* own output before that */
            }
        } else {
            const unsigned in = k_alg_in[alg][op - 1u];
            unsigned a = 0u;
            unsigned b = 0u;
            switch (in) {
            case 1: a = 1; break;
            case 2: a = 2; break;
            case 3: a = 3; break;
            case 5: a = 1; b = 2; break;
            case 6: a = 1; b = 3; break;
            case 7: a = 2; b = 3; break;
            default: break;
            }
            if (a != 0u) {
                mdl = 13u;
                x = stack_select(slot, slot_of(a - 1u, ch));
                if (b != 0u) {
                    y = stack_select(slot, slot_of(b - 1u, ch));
                }
            }
        }
        reg_write(s, slot, R_MOD, (uint16_t)((mdl << 12) | (x << 6) | y));
        if (step != s->step[slot]) {
            /* The conversion divides in 64 bits: skip it when unchanged. */
            s->step[slot] = step;
            reg_write(s, slot, R_PITCH, pitch_word(step));
        }

        const bool carrier = op == 3u || ((k_alg_out[alg] >> op) & 1u) != 0u;
        const unsigned send = carrier ? level : 0u;
        reg_write(s, slot, R_MIX, (uint16_t)((send << 13) | (dipan << 8)));
    }
}

/* PSG slot `k`'s pitch word for `units` (see psg_units): 3,579,545 /
 * (44,100 * units) samples per SCSP sample, or the lowest pitch for 0. */
static uint16_t psg_pitch_word(ym_scsp_t *s, unsigned k, uint32_t units)
{
    if (units == s->psg_units[k]) {
        return s->psg_pitch[k];
    }
    int oct = -8;
    unsigned fns = 0u;
    if (units != 0u) {
        ratio_pitch(3579545u, (uint64_t)SCSP_RATE * units, &oct, &fns);
    }
    const uint16_t word = (uint16_t)((((unsigned)oct & 0xFu) << 11) | fns);
    s->psg_units[k] = units;
    s->psg_pitch[k] = word;
    return word;
}

static void update_psg(ym_scsp_t *s)
{
    for (unsigned ch = 0; ch < 3u; ch++) {
        const unsigned slot = s->psg_slot + ch;
        const uint16_t period = s->psg_period[ch];
        /* f = 3,579,545 / (32 * period): on the 32-sample square loop,
         * 3,579,545 / (44,100 * period) samples per SCSP sample. */
        reg_write(s, slot, R_PITCH, psg_pitch_word(s, ch, period > 1u ? period : 0u));
        const uint8_t atten = (period > 1u) ? s->psg_atten[ch] : 15u;
        reg_write(s, slot, R_TL, k_psg_tl[atten]);
    }
    /* Noise: one sequence sample per shift. The shift rate is the clock
     * / 16 / (2 * N) for N = 16, 32, 64, or tone 2's frequency. */
    const unsigned nslot = s->psg_slot + 3u;
    const unsigned rate = s->psg_noise & 3u;
    const uint32_t n = rate == 3u ? s->psg_period[2] : (16u << rate);
    const uint16_t pitch = psg_pitch_word(s, 3u, n != 0u ? 32u * n : 0u);
    const bool white = (s->psg_noise & 4u) != 0u;
    const uint32_t sa = white ? s->noise_sa : s->periodic_sa;
    reg_write(s, nslot, R_SA, (uint16_t)sa);
    if (s->direct) {
        /* The tables lie in different 64 KiB pages: SA's top bits follow. */
        reg_write(s, nslot, R_CTRL, (uint16_t)(CTRL_LOOP | CTRL_KEY_ON | CTRL_PCM8 | (sa >> 16)));
    }
    reg_write(s, nslot, R_LEA, white ? NOISE_SAMPLES : PERIODIC_SAMPLES);
    reg_write(s, nslot, R_PITCH, pitch);
    reg_write(s, nslot, R_TL, k_psg_tl[s->psg_atten[3]]);
}

/* The state both inits share, and the sine and noise tables in Sound RAM. */
static void init_common(ym_scsp_t *s, const ym_scsp_io_t *io, uint32_t sine, uint32_t periodic,
    uint32_t noise)
{
    memset(s, 0, sizeof(*s));
    s->io = *io;
    s->noise_sa = noise;
    s->periodic_sa = periodic;
    for (unsigned k = 0; k < 4u; k++) {
        s->psg_pitch[k] = (uint16_t)((0xFu & (unsigned)-8) << 11); /* units 0 */
        s->psg_atten[k] = 15u;
    }
    s->psg_dirty = true;
    /* The YM2612 resets with every channel sent to both outputs (ymfm). */
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned c = 0; c < 3u; c++) {
            s->regs[part][0xB4u + c] = 0xC0u;
        }
    }
    for (unsigned i = 0; i < 24u; i++) {
        s->step[i] = 0xFFFFFFFFu;
    }
    for (unsigned i = 0; i < SINE_SAMPLES; i++) {
        s->io.ram16(s->io.ctx, sine + 2u * i, (uint16_t)sine_q15(i, SINE_SAMPLES));
    }
    uint16_t lfsr = 0x8000u;
    for (unsigned i = 0; i < NOISE_SAMPLES; i++) {
        const uint16_t tap = (uint16_t)((lfsr ^ (lfsr >> 3)) & 1u);
        lfsr = (uint16_t)((lfsr >> 1) | (tap << 15));
        s->io.ram8(s->io.ctx, noise + i, (lfsr & 1u) ? 0x60u : 0xA0u);
    }
    for (unsigned i = 0; i < PERIODIC_SAMPLES; i++) {
        s->io.ram8(s->io.ctx, periodic + i, i == 0u ? 0x60u : 0xA0u);
    }
}

/* PSG slots: square loop tones and the noise source, keyed on and silent. */
static void psg_slots(ym_scsp_t *s, uint32_t square)
{
    for (unsigned k = 0; k < 4u; k++) {
        const unsigned slot = s->psg_slot + k;
        reg_force(s, slot, R_SA, (uint16_t)(k == 3u ? s->noise_sa : square));
        reg_force(s, slot, R_LSA, 0u);
        reg_force(s, slot, R_LEA, k == 3u ? NOISE_SAMPLES : SQUARE_SAMPLES);
        reg_force(s, slot, R_EG1, 0x1Fu);
        reg_force(s, slot, R_EG2, 0x1Fu);
        reg_force(s, slot, R_MIX, (uint16_t)(PSG_LEVEL << 13));
    }
}

void ym_scsp_init_direct(ym_scsp_t *s, const ym_scsp_io_t *io, const ym_scsp_direct_t *d)
{
    init_common(s, io, d->sine, d->periodic, d->noise);
    s->direct = true;
    s->fm_mask = d->fm_mask;
    s->psg_slot = d->psg_slot;
    for (unsigned ch = 0; ch < 6u; ch++) {
        if ((d->fm_mask >> ch) & 1u) {
            s->exec_slot = (uint8_t)slot_of(0u, ch);
            break;
        }
    }
    for (unsigned ch = 0; ch < 6u; ch++) {
        if (((d->fm_mask >> ch) & 1u) == 0u) {
            continue;
        }
        for (unsigned op = 0; op < 4u; op++) {
            const unsigned slot = slot_of(op, ch);
            reg_force(s, slot, R_CTRL, CTRL_LOOP);
            reg_force(s, slot, R_MIX, 0u);
            reg_force(s, slot, R_ISEL, 0u);
            reg_force(s, slot, R_LFO, 0u);
            reg_force(s, slot, R_TL, 0xFFu);
            reg_force(s, slot, R_SA, (uint16_t)d->sine);
            reg_force(s, slot, R_LSA, 0u);
            reg_force(s, slot, R_LEA, SINE_SAMPLES);
        }
    }
    psg_slots(s, d->square);
    for (unsigned k = 0; k < 4u; k++) {
        const unsigned slot = s->psg_slot + k;
        reg_force(s, slot, R_ISEL, 0u);
        reg_force(s, slot, R_LFO, 0u);
        reg_force(s, slot, R_TL, 0xFFu);
        reg_force(s, slot, R_CTRL, (uint16_t)(CTRL_LOOP | CTRL_KEY_ON |
            (k == 3u ? CTRL_PCM8 | (s->noise_sa >> 16) : 0u) | CTRL_KEY_EXECUTE));
        s->slot[slot][0] &= (uint16_t)~CTRL_KEY_EXECUTE;
    }
}

void ym_scsp_init(ym_scsp_t *s, const ym_scsp_io_t *io)
{
    init_common(s, io, SINE_OFFSET, PERIODIC_OFFSET, NOISE_OFFSET);
    memset(s_zram_sent, 0, sizeof(s_zram_sent));
    s->fm_mask = 0x3Fu;
    s->psg_slot = PSG_SLOT;
    /* The sound CPU's sequencer and an empty queue; it starts later. Its
     * reset vectors, then every other vector to its last word, `halt`. */
    const uint32_t halt = SEQ_ORIGIN + sizeof(k_seq68k) - 2u;
    for (unsigned v = 0; v < 256u; v++) {
        const uint32_t to = v == 0u ? SEQ_STACK : v == 1u ? SEQ_ORIGIN : halt;
        s->io.ram16(s->io.ctx, 4u * v, (uint16_t)(to >> 16));
        s->io.ram16(s->io.ctx, 4u * v + 2u, (uint16_t)to);
    }
    for (unsigned i = 0; i + 1u < sizeof(k_seq68k); i += 2u) {
        s->io.ram16(s->io.ctx, SEQ_ORIGIN + i, (uint16_t)((k_seq68k[i] << 8) | k_seq68k[i + 1u]));
    }
    for (unsigned i = 0; i < SEQ_CONTROL_SIZE; i += 2u) {
        s->io.ram16(s->io.ctx, SEQ_CONTROL + i, 0u);
    }
    s->io.ram16(s->io.ctx, SEQ_DAC_FILLED, (uint16_t)DAC_LEAD);
    s->io.ram16(s->io.ctx, SEQ_GUARD_MIN, (uint16_t)DAC_GUARD_MIN);
    for (unsigned i = 0; i < YM_SCSP_ZRAM; i += 2u) {
        s->io.ram16(s->io.ctx, SEQ_DAC_MIRROR + i, 0u);
    }
    for (unsigned i = 0; i < SQUARE_SAMPLES; i++) {
        s->io.ram16(s->io.ctx, SQUARE_OFFSET + 2u * i, i < SQUARE_SAMPLES / 2u ? 0x6000u : 0xA000u);
    }
    for (unsigned i = 0; i < YM_SCSP_DAC_RING; i++) {
        s->io.ram8(s->io.ctx, DAC_OFFSET + i, 0u);
    }
    s->io.reg16(s->io.ctx, MASTER_CONTROL, 0x020Fu); /* 4 Mbit RAM, master volume 15 */
    /*
     * No DSP program: the one the BIOS leaves running writes its ring buffer
     * into sound RAM from 0x30000, over the banked sample cache (EXP-0054).
     * An all-zero step writes nothing.
     */
    for (unsigned i = 0; i < DSP_MPRO_WORDS; i++) {
        s->io.reg16(s->io.ctx, DSP_MPRO + 2u * i, 0u);
    }
    for (unsigned slot = 0; slot < 32u; slot++) {
        reg_force(s, slot, R_CTRL, 0u);
        reg_force(s, slot, R_MIX, 0u);
        reg_force(s, slot, R_ISEL, 0u);
        reg_force(s, slot, R_LFO, 0u);
        reg_force(s, slot, R_TL, slot == ZERO_SLOT ? 0x2FFu : 0xFFu);
    }
    /* FM operators: the sine loop. */
    for (unsigned slot = 0; slot < 24u; slot++) {
        reg_force(s, slot, R_SA, SINE_OFFSET);
        reg_force(s, slot, R_LSA, 0u);
        reg_force(s, slot, R_LEA, SINE_SAMPLES);
        reg_force(s, slot, R_CTRL, CTRL_LOOP);
    }
    /* DAC: 8-bit ring at 44,100 Hz (OCT 0, FNS 0), always keyed on. Each
     * value repeats, so interpolation only touches the steps. */
    reg_force(s, DAC_SLOT, R_SA, (uint16_t)DAC_OFFSET);
    reg_force(s, DAC_SLOT, R_LSA, 0u);
    reg_force(s, DAC_SLOT, R_LEA, YM_SCSP_DAC_RING);
    reg_force(s, DAC_SLOT, R_EG1, 0x1Fu);
    reg_force(s, DAC_SLOT, R_EG2, 0x1Fu);
    reg_force(s, DAC_SLOT, R_TL, 0x100u); /* direct: no envelope */
    reg_force(s, DAC_SLOT, R_PITCH, 0u);
    reg_force(s, DAC_SLOT, R_MIX, 0u); /* off until register $2B turns it on */
    psg_slots(s, SQUARE_OFFSET);
    /* Clock: a 16-bit address at OCT 7 (128 wave samples per SCSP sample)
     * wraps every 512 SCSP samples, so its monitored step (address bits
     * 15-12) counts 32 samples; EG bypass keeps it reading, no send keeps it
     * silent. The sound CPU's sequencer keeps time with it. */
    reg_force(s, CLOCK_SLOT, R_SA, SINE_OFFSET);
    reg_force(s, CLOCK_SLOT, R_LSA, 0u);
    reg_force(s, CLOCK_SLOT, R_LEA, 0xFFFFu);
    reg_force(s, CLOCK_SLOT, R_EG2, EG_BYPASS);
    reg_force(s, CLOCK_SLOT, R_TL, 0x1FFu);
    reg_force(s, CLOCK_SLOT, R_PITCH, (uint16_t)(7u << 11));
    reg_force(s, CLOCK_SLOT, R_CTRL, CTRL_LOOP | CTRL_KEY_ON | CTRL_KEY_EXECUTE);
    s->slot[CLOCK_SLOT][0] = CTRL_LOOP | CTRL_KEY_ON;
    s->io.reg16(s->io.ctx, SLOT_MONITOR, (uint16_t)(CLOCK_SLOT << 11));
    s->io.wait_sample(s->io.ctx);
    /*
     * From here register writes go through the queue. The DAC and PSG key
     * on at sequencer time 0, as soon as the sound CPU runs, so the DAC
     * ring's play position and the sequencer's clock share an origin.
     */
    s->seq_running = true;
    s->seq_time = 0u;
    s->seq_wait_left = SEQ_WAIT_SAMPLES;
    for (unsigned k = 0; k < 4u; k++) {
        const uint16_t ctrl = (uint16_t)(CTRL_LOOP | CTRL_KEY_ON | (k == 3u ? CTRL_PCM8 : 0u));
        reg_force(s, PSG_SLOT + k, R_CTRL, ctrl);
    }
    reg_force(s, DAC_SLOT, R_CTRL,
        CTRL_LOOP | CTRL_PCM8 | CTRL_KEY_ON | CTRL_KEY_EXECUTE | (DAC_OFFSET >> 16));
    s->dac_value = 0x80u;
    s->dac_filled = DAC_LEAD;
    s->dac_shift = DAC_LEAD;
    s->dac_lead_avg = DAC_LEAD * 16;
    s->frame_ym = 0u;
    s->frame_ring = DAC_LEAD;
    s->scsp_now = 0u;
    s->seq_now = 0u;
    seq_commit(s);
}

static uint32_t dac_sample_in_frame(const ym_scsp_t *s, uint32_t ym_sample);
static void dac_entry(ym_scsp_t *s, uint8_t op, uint8_t arg, uint16_t ptr, uint16_t end,
    uint16_t delay, uint32_t time, uint32_t base);

void ym_scsp_reg(ym_scsp_t *s, unsigned part, uint8_t reg, uint8_t value)
{
    const uint8_t latch = s->addr[part & 1u];
    ym_scsp_write(s, (uint8_t)((part & 1u) * 2u), reg);
    ym_scsp_write(s, (uint8_t)((part & 1u) * 2u + 1u), value);
    s->addr[part & 1u] = latch;
}

void ym_scsp_write(ym_scsp_t *s, uint8_t port, uint8_t value)
{
    const unsigned part = (port >> 1) & 1u;
    if ((port & 1u) == 0u) {
        s->addr[part] = value;
        return;
    }
    const uint8_t reg = s->addr[part];
    if (part == 0u && reg < 0x30u) {
        s->regs[0][reg] = value;
        if (reg == 0x28u) {
            const unsigned c = value & 3u;
            if (c == 3u) {
                return;
            }
            const unsigned ch = c + ((value & 4u) ? 3u : 0u);
            const uint8_t keys = (uint8_t)(value >> 4);
            s->key_on_edge[ch] |= (uint8_t)(keys & (uint8_t)~s->key[ch]);
            s->key[ch] = keys;
        } else if (reg == 0x2Bu) {
            const bool on = (value & 0x80u) != 0u;
            if (on != s->dac_enable) {
                s->dac_enable = on;
                s->dirty |= 1u << 5;
            }
        } else if (reg == 0x2Au) {
            s->dac_value = value;
        } else if (reg == 0x27u) {
            s->dirty |= 1u << 2;
        } else if (reg == 0x22u) {
            s->dirty = 0x3Fu; /* every channel's LFO depth follows it */
        }
        return;
    }
    if (reg < 0x30u) {
        return;
    }
    s->regs[part][reg] = value;
    const unsigned c = reg & 3u;
    if (reg >= 0xA0u && reg < 0xB0u) {
        if (reg >= 0xA4u && reg <= 0xA6u) {
            s->fnum_hi[part][c] = value;
        } else if (reg >= 0xACu && reg <= 0xAEu) {
            s->fnum_hi[part][3] = value;
            s->regs[part][reg] = value;
        } else if (reg <= 0xA2u) {
            s->block_fnum[part * 3u + c] =
                (uint16_t)(((s->fnum_hi[part][c] & 0x3Fu) << 8) | value);
            s->dirty |= (uint8_t)(1u << (part * 3u + c));
        } else if (part == 0u && reg >= 0xA8u && reg <= 0xAAu) {
            s->ch3_block_fnum[reg - 0xA8u] =
                (uint16_t)(((s->fnum_hi[0][3] & 0x3Fu) << 8) | value);
            s->dirty |= 1u << 2;
        }
        return;
    }
    if (c == 3u) {
        return;
    }
    s->dirty |= (uint8_t)(1u << (part * 3u + c));
}

void ym_scsp_psg_write(ym_scsp_t *s, uint8_t value)
{
    if ((value & 0x80u) != 0u) {
        s->psg_latch = (uint8_t)((value >> 4) & 7u);
        const unsigned ch = s->psg_latch >> 1;
        if ((s->psg_latch & 1u) != 0u) {
            s->psg_atten[ch] = value & 0x0Fu;
        } else if (ch == 3u) {
            s->psg_noise = value & 7u;
        } else {
            s->psg_period[ch] = (uint16_t)((s->psg_period[ch] & 0x3F0u) | (value & 0x0Fu));
        }
    } else {
        const unsigned ch = s->psg_latch >> 1;
        if ((s->psg_latch & 1u) != 0u) {
            s->psg_atten[ch] = value & 0x0Fu;
        } else if (ch == 3u) {
            s->psg_noise = value & 7u;
        } else {
            s->psg_period[ch] = (uint16_t)((s->psg_period[ch] & 0x00Fu) | ((value & 0x3Fu) << 4));
        }
    }
    s->psg_dirty = true;
}

/* Ring sample of a YM sample, exactly (64-bit; once per frame). */
static uint32_t dac_sample_at(const ym_scsp_t *s, uint32_t ym_sample)
{
    return (uint32_t)((int32_t)(((uint64_t)ym_sample * YM_SCSP_DAC_RATE) / YM_RATE_NUM) +
                      s->dac_shift);
}

/* 44,100 / 53,267 in 0.16 fixed point. */
enum { YM_TO_RING_Q16 = 54260 };

/* Ring sample of a YM sample in the current frame: 32-bit arithmetic only,
 * since there are about 220 DAC events per frame and the SH-2 divides 64-bit
 * numbers in a library call. */
static uint32_t dac_sample_in_frame(const ym_scsp_t *s, uint32_t ym_sample)
{
    const uint32_t offset = ym_sample > s->frame_ym ? ym_sample - s->frame_ym : 0u;
    return s->frame_ring + ((offset * YM_TO_RING_Q16) >> 16);
}

/* Queue an entry for the sound CPU's DAC sample player. */
static void dac_entry(ym_scsp_t *s, uint8_t op, uint8_t arg, uint16_t ptr, uint16_t end,
    uint16_t delay, uint32_t time, uint32_t base)
{
    const uint16_t next = (uint16_t)((s->dac_write + 1u) & (SEQ_DAC_ENTRIES - 1u));
    if (next == s->dac_read && !seq_room(s, next, &s->dac_read, SEQ_DAC_READ)) {
        return;
    }
    const uint32_t at = SEQ_DAC_QUEUE + 16u * s->dac_write;
    s->io.ram16(s->io.ctx, at, (uint16_t)((op << 8) | arg));
    s->io.ram16(s->io.ctx, at + 2u, ptr);
    s->io.ram16(s->io.ctx, at + 4u, end);
    s->io.ram16(s->io.ctx, at + 6u, delay);
    s->io.ram16(s->io.ctx, at + 8u, (uint16_t)(time >> 16));
    s->io.ram16(s->io.ctx, at + 10u, (uint16_t)time);
    if (op == DAC_PLAY) {
        s->io.ram16(s->io.ctx, at + 12u, (uint16_t)(base >> 16));
        s->io.ram16(s->io.ctx, at + 14u, (uint16_t)base);
    }
    s->dac_write = next;
}

/* Ring samples the sound CPU fills up to `n` (its decoded samples, held),
 * from the fraction `frac` (16 bits) of sample `n` on. */
static void dac_release_frac(ym_scsp_t *s, uint32_t n, uint32_t frac)
{
    dac_entry(s, DAC_RELEASE, 0u, 0u, 0u, 0u, (n << 16) + frac, 0u);
    if ((int32_t)(n - s->dac_filled) > 0) {
        s->dac_filled = n;
    }
}

static void dac_release(ym_scsp_t *s, uint32_t n)
{
    dac_release_frac(s, n, 0u);
}

/* Move the DAC timeline by `d` samples; back drops unplayed samples. */
static void dac_shift(ym_scsp_t *s, int32_t d)
{
    s->dac_shift += d;
    dac_entry(s, DAC_SHIFT, 0u, 0u, 0u, 0u, (uint32_t)d, 0u);
    if (d < 0) {
        s->dac_filled += (uint32_t)d;
    }
}

/*
 * Measure playback with the sequencer's clock and keep the DAC ring's lead within
 * bounds: guest frames and SCSP samples run at slightly different rates, and
 * frames may be late or come in bursts.
 */
static void dac_pace(ym_scsp_t *s)
{
    const uint16_t now = s->io.ram_read16(s->io.ctx, SEQ_CONTROL + 4u);
    s->scsp_now += (uint16_t)(now - s->seq_now);
    s->seq_now = now;
    const uint32_t play = s->scsp_now; /* the ring plays at 44,100 Hz */
    const int32_t lead = (int32_t)(s->dac_filled - play);
    if (lead < DAC_MIN_LEAD) {
        /* Behind: hold the last value up to the resume lead. Below zero
         * the ring played samples not filled this time round. */
        s->dac_jumps_fwd++;
        s->dac_underruns += lead < 0;
        dac_shift(s, (int32_t)DAC_RESUME_LEAD - lead);
        dac_release(s, play + DAC_RESUME_LEAD);
        s->dac_lead_avg = DAC_RESUME_LEAD * 16;
    } else if (lead > DAC_MAX_LEAD) {
        /* Ahead: the unplayed excess is overwritten by later samples. */
        s->dac_jumps_back++;
        dac_shift(s, (int32_t)DAC_LEAD - lead);
        s->dac_lead_avg = DAC_LEAD * 16;
    } else {
        /*
         * Steer the average lead (over about 16 frames; a frame's lead
         * varies with when its emulation ends) to the target by a few
         * samples: frames and SCSP samples run at slightly different rates.
         * A later timeline holds the last value a little longer; an earlier
         * one overwrites a few unplayed samples.
         */
        s->dac_lead_avg += lead - s->dac_lead_avg / 16;
        int32_t nudge = ((int32_t)DAC_LEAD - s->dac_lead_avg / 16) / 16;
        if (nudge > DAC_NUDGE) {
            nudge = DAC_NUDGE;
        } else if (nudge < -DAC_NUDGE) {
            nudge = -DAC_NUDGE;
        }
        if (nudge != 0) {
            dac_shift(s, nudge);
        }
    }
}

void ym_scsp_dac(ym_scsp_t *s, uint32_t ym_sample, uint8_t value)
{
    dac_entry(s, DAC_VALUE, value, 0u, 0u, 0u, dac_sample_in_frame(s, ym_sample) << 16, 0u);
}

/*
 * The cache slot holding ROM bank `bank`, taking over the oldest if it is
 * not there yet. The second game's driver reaches five banks, fewer than
 * the slots, so a playing sample's bank is never taken over there.
 */
static unsigned dac_bank_slot(ym_scsp_t *s, uint32_t bank)
{
    for (unsigned i = 0; i < YM_SCSP_DAC_BANKS; i++) {
        if (s->bank_tag[i] == bank + 1u) {
            return i;
        }
    }
    const unsigned i = s->bank_next;
    s->bank_next = (uint8_t)((i + 1u) % YM_SCSP_DAC_BANKS);
    s->bank_tag[i] = bank + 1u;
    memset(s->bank_sent[i], 0, sizeof(s->bank_sent[i]));
    return i;
}

void ym_scsp_dac_play(ym_scsp_t *s, uint32_t frame_mclk, const uint8_t *data, uint32_t bank,
    uint16_t ptr, uint16_t len, uint8_t delay)
{
    const uint32_t offset = (uint32_t)(((uint64_t)frame_mclk * DAC_MCLK_TO_RING_Q24) >> 24);
    const uint32_t time = (s->frame_ring << 16) + offset;
    /* The play in progress fills the ring up to the request first, so that
     * the request cuts it there and not at the last frame's end (EXP-0061). */
    dac_release_frac(s, s->frame_ring + (offset >> 16), offset & 0xFFFFu);
    if (len == 0u) {
        dac_entry(s, DAC_PLAY, 0u, 0u, 0u, 0u, time, 0u);
        return;
    }
    const uint32_t end = (uint32_t)ptr + len;
    if (bank == YM_SCSP_DAC_LOCAL) {
        /* Bring the sample's bytes in the sound CPU's image of Z80 RAM up
         * to date: they rarely change, so compare with what was sent. */
        for (uint32_t a = ptr & ~1u; a < end && a + 1u < YM_SCSP_ZRAM; a += 2u) {
            if (s_zram_sent[a] != data[a] || s_zram_sent[a + 1u] != data[a + 1u]) {
                s_zram_sent[a] = data[a];
                s_zram_sent[a + 1u] = data[a + 1u];
                s->io.ram16(s->io.ctx, SEQ_DAC_MIRROR + a, (uint16_t)((data[a] << 8) | data[a + 1u]));
            }
        }
        dac_entry(s, DAC_PLAY, 1u, ptr, (uint16_t)end, delay, time, SEQ_DAC_MIRROR);
        return;
    }
    /* A banked sample: offsets in its bank, whose image holds the ROM's
     * bytes; send the chunks it covers that were not sent yet. */
    const uint32_t from = (uint32_t)ptr - YM_SCSP_BANK;
    const uint32_t to = end - YM_SCSP_BANK;
    if (ptr < YM_SCSP_BANK || to > YM_SCSP_BANK) {
        dac_entry(s, DAC_PLAY, 0u, 0u, 0u, 0u, time, 0u);
        return;
    }
    const unsigned slot = dac_bank_slot(s, bank);
    const uint32_t image = SEQ_DAC_BANKS + slot * (uint32_t)YM_SCSP_BANK;
    for (uint32_t c = from / YM_SCSP_BANK_CHUNK; c * YM_SCSP_BANK_CHUNK < to; c++) {
        uint8_t *const sent = &s->bank_sent[slot][c >> 3];
        if ((*sent & (1u << (c & 7u))) != 0u) {
            continue;
        }
        *sent = (uint8_t)(*sent | (1u << (c & 7u)));
        const uint8_t *const src = data + c * YM_SCSP_BANK_CHUNK;
        for (uint32_t i = 0; i < YM_SCSP_BANK_CHUNK; i += 2u) {
            s->io.ram16(s->io.ctx, image + c * YM_SCSP_BANK_CHUNK + i,
                (uint16_t)((src[i] << 8) | src[i + 1u]));
        }
    }
    dac_entry(s, DAC_PLAY, 1u, (uint16_t)from, (uint16_t)to, delay, time, image);
}

uint32_t ym_scsp_dac_cache_check(const ym_scsp_t *s, const uint8_t *rom, uint32_t rom_size,
    uint32_t *first)
{
    uint32_t bad = 0u;
    *first = 0u;
    for (unsigned slot = 0; slot < YM_SCSP_DAC_BANKS; slot++) {
        if (s->bank_tag[slot] == 0u) {
            continue;
        }
        const uint32_t bank = s->bank_tag[slot] - 1u;
        const uint32_t image = SEQ_DAC_BANKS + slot * (uint32_t)YM_SCSP_BANK;
        for (uint32_t c = 0; c < YM_SCSP_BANK / YM_SCSP_BANK_CHUNK; c++) {
            if ((s->bank_sent[slot][c >> 3] & (1u << (c & 7u))) == 0u) {
                continue;
            }
            for (uint32_t i = 0; i < YM_SCSP_BANK_CHUNK; i += 2u) {
                const uint32_t at = c * YM_SCSP_BANK_CHUNK + i;
                if (bank + at + 1u >= rom_size) {
                    break;
                }
                const uint16_t want = (uint16_t)((rom[bank + at] << 8) | rom[bank + at + 1u]);
                const uint16_t got = s->io.ram_read16(s->io.ctx, image + at);
                if (got != want) {
                    if (bad == 0u) {
                        *first = image + at;
                    }
                    bad += (uint32_t)((got >> 8) != (want >> 8)) + (uint32_t)((got & 0xFFu) != (want & 0xFFu));
                }
            }
        }
    }
    return bad;
}

void ym_scsp_slot_key(ym_scsp_t *s, unsigned slot, uint16_t ctrl, const uint16_t words[12])
{
    reg_force(s, slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_EXECUTE));
    for (unsigned w = 1u; w < 12u; w++) {
        reg_force(s, slot, 2u * w, words[w]);
    }
    seq_push(s, SEQ_DELAY, SEQ_KEY_DELAY);
    reg_force(s, slot, R_CTRL, (uint16_t)(ctrl | CTRL_KEY_ON | CTRL_KEY_EXECUTE));
    s->slot[slot][0] = (uint16_t)(ctrl | CTRL_KEY_ON);
    seq_commit(s);
}

void ym_scsp_at(ym_scsp_t *s, uint32_t ym_sample)
{
    if (!s->batch_set) {
        s->batch_ym = ym_sample;
        s->batch_set = true;
    }
}

void ym_scsp_flush(ym_scsp_t *s, uint32_t ym_sample_end)
{
    /*
     * This frame's register changes take effect on the DAC ring's
     * timeline, at the time of its first sound write, when the sound CPU's
     * clock reaches that point.
     */
    if (!s->direct) {
        s->seq_time = dac_sample_in_frame(s, s->batch_set ? s->batch_ym : ym_sample_end);
        s->batch_set = false;
        s->seq_wait_left = SEQ_WAIT_SAMPLES;
        if (s->seq_resync) {
            seq_resend(s);
        }
    }
    for (unsigned ch = 0; ch < 6u; ch++) {
        if (((s->fm_mask >> ch) & 1u) == 0u) {
            continue;
        }
        if ((s->dirty & (1u << ch)) != 0u || s->key_on_edge[ch] != 0u) {
            update_channel(s, ch);
        }
    }
    s->dirty = 0u;
    if (s->psg_dirty) {
        update_psg(s);
        s->psg_dirty = false;
    }

    /* Key-offs (and re-triggers), then key-ons a sample later. */
    bool off = false;
    bool on = false;
    for (unsigned ch = 0; ch < 6u; ch++) {
        if (((s->fm_mask >> ch) & 1u) == 0u) {
            continue;
        }
        for (unsigned op = 0; op < 4u; op++) {
            const unsigned slot = slot_of(op, ch);
            const bool want = (s->key[ch] >> op) & 1u;
            const bool edge = (s->key_on_edge[ch] >> op) & 1u;
            if (s->slot_key[slot] && (!want || edge)) {
                reg_write(s, slot, R_CTRL, CTRL_LOOP);
                s->slot_key[slot] = 0u;
                off = true;
            }
            if (want && !s->slot_key[slot]) {
                on = true;
            }
        }
    }
    const unsigned x = s->exec_slot;
    if (off) {
        reg_force(s, x, R_CTRL, (uint16_t)(s->slot[x][0] | CTRL_KEY_EXECUTE));
        s->slot[x][0] &= (uint16_t)~CTRL_KEY_EXECUTE;
        if (on && s->direct) {
            s->io.wait_sample(s->io.ctx);
        } else if (on) {
            seq_push(s, SEQ_DELAY, SEQ_KEY_DELAY);
        }
    }
    if (on) {
        for (unsigned ch = 0; ch < 6u; ch++) {
            if (((s->fm_mask >> ch) & 1u) == 0u) {
                continue;
            }
            for (unsigned op = 0; op < 4u; op++) {
                const unsigned slot = slot_of(op, ch);
                if (((s->key[ch] >> op) & 1u) && !s->slot_key[slot]) {
                    reg_write(s, slot, R_CTRL, CTRL_LOOP | CTRL_KEY_ON);
                    s->slot_key[slot] = 1u;
                }
            }
        }
        reg_force(s, x, R_CTRL, (uint16_t)(s->slot[x][0] | CTRL_KEY_EXECUTE));
        s->slot[x][0] &= (uint16_t)~CTRL_KEY_EXECUTE;
    }
    memset(s->key_on_edge, 0, sizeof(s->key_on_edge));
    if (s->direct) {
        return;
    }

    dac_release(s, dac_sample_at(s, ym_sample_end));
    dac_pace(s);
    seq_commit(s);
    s->frame_ym = ym_sample_end;
    s->frame_ring = dac_sample_at(s, ym_sample_end);
    s->dac_frames++;
}
