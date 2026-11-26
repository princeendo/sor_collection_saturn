#include "ym_scsp.h"

#include <string.h>

/* Sound RAM layout. */
enum {
    SINE_OFFSET = 0x01000,   /* 1,024 16-bit samples */
    SINE_SAMPLES = 1024,
    SQUARE_OFFSET = 0x01800, /* 32 16-bit samples */
    SQUARE_SAMPLES = 32,
    DAC_OFFSET = 0x02000,    /* YM_SCSP_DAC_RING 8-bit samples */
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
     * data was late: the timeline jumps forward to DAC_RESUME_LEAD, low, so
     * the frames that catch up do not push it past DAC_MAX_LEAD, near the
     * ring's size, where it jumps back.
     */
    DAC_LEAD = 1800,
    DAC_MIN_LEAD = 400,
    DAC_RESUME_LEAD = 900,
    DAC_MAX_LEAD = 3300,
    DAC_NUDGE = 8,
    /* The sound CPU's register sequencer (tools/audio/scsp_seq68k.py). */
    SEQ_ORIGIN = 0x00400,   /* program; vectors below it */
    SEQ_STACK = 0x00E00,
    SEQ_CONTROL = 0x00F00,  /* write index, read index, samples now, magic */
    SEQ_QUEUE = 0x11000,    /* entries: time (32 bits), offset, value */
    SEQ_ENTRIES = 1024,
    SEQ_DELAY = 0xFFFF,     /* offset of a busy-wait entry */
    /* DAC runs for the sequencer to fill the ring with (EXP-0032): a count
     * of samples to repeat the held value for, then the value to hold; or
     * SEQ_DAC_BACK and how far to move the filled address back. */
    SEQ_DAC_QUEUE = 0x00800,
    SEQ_DAC_ENTRIES = 512,
    SEQ_DAC_BACK = 0xFF,
    SEQ_DAC_MAX_RUN = 254,
    SEQ_DAC_WRITE = SEQ_CONTROL + 8,
    SEQ_DAC_READ = SEQ_CONTROL + 10,
    SEQ_DAC_FILLED = SEQ_CONTROL + 12,
    SEQ_CONTROL_SIZE = 22,
    /* Loop iterations (10 cycles each at 11.3 MHz) for a key-off to take
     * effect before the key-on: over one SCSP sample (256 cycles). */
    SEQ_KEY_DELAY = 40,
    /* Wait this many samples for queue space before dropping writes. */
    SEQ_WAIT_SAMPLES = 4096,
};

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
    s->io.ram16(s->io.ctx, SEQ_DAC_WRITE, (uint16_t)(SEQ_DAC_QUEUE + 2u * s->dac_write));
}

/* The sound CPU's read index of a queue: the register queue keeps an
 * index, the DAC queue an address. */
static uint16_t seq_read_index(ym_scsp_t *s, uint32_t read_offset)
{
    const uint16_t v = s->io.ram_read16(s->io.ctx, read_offset);
    return read_offset == SEQ_DAC_READ ? (uint16_t)((v - SEQ_DAC_QUEUE) >> 1) : v;
}

/*
 * A queue looked full: its next write index is `next` and the sound CPU
 * keeps its read position at `read_offset`. Commit and wait for it to
 * drain; false, dropping the entry, if it does not (and stop waiting until
 * the next flush). Out of line: it is rare.
 */
__attribute__((noinline)) static bool seq_room(ym_scsp_t *s, uint16_t next, uint16_t *read,
    uint32_t read_offset)
{
    *read = seq_read_index(s, read_offset);
    if (next == *read && !s->seq_stalled) {
        seq_commit(s);
        for (unsigned i = 0; i < SEQ_WAIT_SAMPLES && next == *read; i++) {
            s->io.wait_sample(s->io.ctx);
            *read = seq_read_index(s, read_offset);
        }
    }
    if (next == *read) {
        s->seq_stalled = true;
        s->seq_dropped++;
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

static void update_psg(ym_scsp_t *s)
{
    for (unsigned ch = 0; ch < 3u; ch++) {
        const unsigned slot = PSG_SLOT + ch;
        const uint16_t period = s->psg_period[ch];
        /* f = 3,579,545 / (32 * period): on the 32-sample square loop,
         * 3,579,545 / (44,100 * period) samples per SCSP sample. */
        int oct = -8;
        unsigned fns = 0u;
        if (period > 1u) {
            ratio_pitch(3579545u, (uint64_t)SCSP_RATE * period, &oct, &fns);
        }
        reg_write(s, slot, R_PITCH, (uint16_t)((((unsigned)oct & 0xFu) << 11) | fns));
        const uint8_t atten = (period > 1u) ? s->psg_atten[ch] : 15u;
        reg_write(s, slot, R_TL, k_psg_tl[atten]);
    }
    /* Noise: one sequence sample per shift. The shift rate is the clock
     * / 16 / (2 * N) for N = 16, 32, 64, or tone 2's frequency. */
    const unsigned nslot = PSG_SLOT + 3u;
    const unsigned rate = s->psg_noise & 3u;
    const uint32_t n = rate == 3u ? s->psg_period[2] : (16u << rate);
    int oct = -8;
    unsigned fns = 0u;
    if (n != 0u) {
        ratio_pitch(3579545u, (uint64_t)SCSP_RATE * 32u * n, &oct, &fns);
    }
    const bool white = (s->psg_noise & 4u) != 0u;
    reg_write(s, nslot, R_SA, white ? NOISE_OFFSET : PERIODIC_OFFSET);
    reg_write(s, nslot, R_LEA, white ? NOISE_SAMPLES : PERIODIC_SAMPLES);
    reg_write(s, nslot, R_PITCH, (uint16_t)((((unsigned)oct & 0xFu) << 11) | fns));
    reg_write(s, nslot, R_TL, k_psg_tl[s->psg_atten[3]]);
}

void ym_scsp_init(ym_scsp_t *s, const ym_scsp_io_t *io)
{
    memset(s, 0, sizeof(*s));
    s->io = *io;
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
    s->io.ram16(s->io.ctx, SEQ_DAC_FILLED,
        (uint16_t)(DAC_OFFSET + (DAC_LEAD & (YM_SCSP_DAC_RING - 1u))));
    s->io.ram16(s->io.ctx, SEQ_DAC_READ, SEQ_DAC_QUEUE);
    for (unsigned i = 0; i < 24u; i++) {
        s->step[i] = 0xFFFFFFFFu;
    }
    for (unsigned i = 0; i < SINE_SAMPLES; i++) {
        s->io.ram16(s->io.ctx, SINE_OFFSET + 2u * i, (uint16_t)sine_q15(i, SINE_SAMPLES));
    }
    for (unsigned i = 0; i < SQUARE_SAMPLES; i++) {
        s->io.ram16(s->io.ctx, SQUARE_OFFSET + 2u * i, i < SQUARE_SAMPLES / 2u ? 0x6000u : 0xA000u);
    }
    for (unsigned i = 0; i < YM_SCSP_DAC_RING; i++) {
        s->io.ram8(s->io.ctx, DAC_OFFSET + i, 0u);
    }
    uint16_t lfsr = 0x8000u;
    for (unsigned i = 0; i < NOISE_SAMPLES; i++) {
        const uint16_t tap = (uint16_t)((lfsr ^ (lfsr >> 3)) & 1u);
        lfsr = (uint16_t)((lfsr >> 1) | (tap << 15));
        s->io.ram8(s->io.ctx, NOISE_OFFSET + i, (lfsr & 1u) ? 0x60u : 0xA0u);
    }
    for (unsigned i = 0; i < PERIODIC_SAMPLES; i++) {
        s->io.ram8(s->io.ctx, PERIODIC_OFFSET + i, i == 0u ? 0x60u : 0xA0u);
    }
    s->io.reg16(s->io.ctx, MASTER_CONTROL, 0x020Fu); /* 4 Mbit RAM, master volume 15 */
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
    reg_force(s, DAC_SLOT, R_SA, DAC_OFFSET);
    reg_force(s, DAC_SLOT, R_LSA, 0u);
    reg_force(s, DAC_SLOT, R_LEA, YM_SCSP_DAC_RING);
    reg_force(s, DAC_SLOT, R_EG1, 0x1Fu);
    reg_force(s, DAC_SLOT, R_EG2, 0x1Fu);
    reg_force(s, DAC_SLOT, R_TL, 0x100u); /* direct: no envelope */
    reg_force(s, DAC_SLOT, R_PITCH, 0u);
    reg_force(s, DAC_SLOT, R_MIX, (uint16_t)(DAC_LEVEL << 13));
    /* PSG: square loop tones and the noise source. */
    for (unsigned k = 0; k < 4u; k++) {
        const unsigned slot = PSG_SLOT + k;
        reg_force(s, slot, R_SA, k == 3u ? NOISE_OFFSET : SQUARE_OFFSET);
        reg_force(s, slot, R_LSA, 0u);
        reg_force(s, slot, R_LEA, k == 3u ? NOISE_SAMPLES : SQUARE_SAMPLES);
        reg_force(s, slot, R_EG1, 0x1Fu);
        reg_force(s, slot, R_EG2, 0x1Fu);
        reg_force(s, slot, R_MIX, (uint16_t)(PSG_LEVEL << 13));
    }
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
    for (unsigned k = 0; k < 4u; k++) {
        const uint16_t ctrl = (uint16_t)(CTRL_LOOP | CTRL_KEY_ON | (k == 3u ? CTRL_PCM8 : 0u));
        reg_force(s, PSG_SLOT + k, R_CTRL, ctrl);
    }
    reg_force(s, DAC_SLOT, R_CTRL, CTRL_LOOP | CTRL_PCM8 | CTRL_KEY_ON | CTRL_KEY_EXECUTE);
    for (unsigned k = 0; k < 4u; k++) {
        s->psg_atten[k] = 15u;
    }
    s->psg_dirty = true;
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

/*
 * Queue a DAC run for the sound CPU: repeat the held value for `count`
 * samples (up to SEQ_DAC_MAX_RUN), then hold `value`; or, with count
 * SEQ_DAC_BACK, move the filled address back `value` samples.
 */
static void dac_push(ym_scsp_t *s, uint8_t count, uint8_t value)
{
    const uint16_t next = (uint16_t)((s->dac_write + 1u) & (SEQ_DAC_ENTRIES - 1u));
    if (next == s->dac_read && !seq_room(s, next, &s->dac_read, SEQ_DAC_READ)) {
        return;
    }
    const uint32_t at = SEQ_DAC_QUEUE + 2u * s->dac_write;
    uint16_t word = (uint16_t)((count << 8) | value);
    if (s->io.ram != NULL) {
        /* One 16-bit store, big-endian as the SCSP sees it. */
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
        word = __builtin_bswap16(word);
#endif
        *(volatile uint16_t *)(void *)(s->io.ram + at) = word;
    } else {
        s->io.ram16(s->io.ctx, at, word);
    }
    s->dac_write = next;
}

static uint8_t dac_byte(const ym_scsp_t *s)
{
    return s->dac_enable ? (uint8_t)(s->dac_value - 0x80u) : 0u;
}

/* Repeat the held value up to ring sample n, then hold `v`. */
static void dac_run_to(ym_scsp_t *s, uint32_t n, uint8_t v)
{
    int32_t left = (int32_t)(n - s->dac_filled);
    while (left > SEQ_DAC_MAX_RUN) {
        dac_push(s, SEQ_DAC_MAX_RUN, s->dac_sent);
        left -= SEQ_DAC_MAX_RUN;
    }
    dac_push(s, (uint8_t)(left > 0 ? left : 0), v);
    if (left > 0) {
        s->dac_filled = n;
    }
    s->dac_sent = v;
}

/* The held value changed (the DAC was switched on or off): hold it from
 * the filled position on. */
static void dac_hold(ym_scsp_t *s)
{
    const uint8_t v = dac_byte(s);
    if (v != s->dac_sent) {
        dac_push(s, 0u, v);
        s->dac_sent = v;
    }
}

/* Fill the DAC ring with the held value up to absolute ring sample n. */
static void dac_fill(ym_scsp_t *s, uint32_t n)
{
    dac_hold(s);
    if ((int32_t)(n - s->dac_filled) > 0) {
        dac_run_to(s, n, s->dac_sent);
    }
}

/* Set the filled position back: later samples overwrite the unplayed rest. */
static void dac_truncate(ym_scsp_t *s, uint32_t n)
{
    uint32_t back = s->dac_filled - n;
    while (back > 0u) {
        const uint8_t step = back > 255u ? 255u : (uint8_t)back;
        dac_push(s, SEQ_DAC_BACK, step);
        back -= step;
    }
    s->dac_filled = n;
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
        /* Behind: hold the last value up to the resume lead. */
        s->dac_shift += (int32_t)DAC_RESUME_LEAD - lead;
        dac_fill(s, play + DAC_RESUME_LEAD);
        s->dac_lead_avg = DAC_RESUME_LEAD * 16;
    } else if (lead > DAC_MAX_LEAD) {
        /* Ahead: the unplayed excess is overwritten by later samples. */
        s->dac_shift -= lead - (int32_t)DAC_LEAD;
        dac_truncate(s, play + DAC_LEAD);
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
        s->dac_shift += nudge;
        if (nudge < 0) {
            dac_truncate(s, s->dac_filled + (uint32_t)nudge);
        }
    }
}

void ym_scsp_dac(ym_scsp_t *s, uint32_t ym_sample, uint8_t value)
{
    /* One run when the held value changes: the sound CPU fills the gap
     * before it with the old value. */
    dac_hold(s);
    s->dac_value = value;
    const uint8_t v = dac_byte(s);
    if (v != s->dac_sent) {
        dac_run_to(s, dac_sample_in_frame(s, ym_sample), v);
    }
}

void ym_scsp_dacs(ym_scsp_t *s, const ym_scsp_dac_t *dac, unsigned count)
{
    unsigned i = 0;
    uint16_t room = (uint16_t)((s->dac_read - s->dac_write - 1u) & (SEQ_DAC_ENTRIES - 1u));
    if (room < count) {
        s->dac_read = seq_read_index(s, SEQ_DAC_READ);
        room = (uint16_t)((s->dac_read - s->dac_write - 1u) & (SEQ_DAC_ENTRIES - 1u));
    }
    /*
     * Fast path, with its state in registers: the DAC is on and holding
     * what the sound CPU holds, every sample fits in the queue, and runs
     * are short. A sample it cannot take, and the rest, go one by one.
     */
    if (s->dac_enable && s->io.ram != NULL && s->dac_sent == dac_byte(s) && room >= count) {
        volatile uint16_t *const queue = (volatile uint16_t *)(void *)(s->io.ram + SEQ_DAC_QUEUE);
        const uint32_t frame_ym = s->frame_ym;
        const uint32_t frame_ring = s->frame_ring;
        uint32_t filled = s->dac_filled;
        uint16_t write = s->dac_write;
        uint8_t sent = s->dac_sent;
        for (; i < count; i++) {
            const uint8_t v = (uint8_t)(dac[i].value - 0x80u);
            if (v == sent) {
                continue;
            }
            const uint32_t ym = dac[i].ym_sample;
            const uint32_t pos =
                frame_ring + (((ym > frame_ym ? ym - frame_ym : 0u) * YM_TO_RING_Q16) >> 16);
            int32_t left = (int32_t)(pos - filled);
            if (left > SEQ_DAC_MAX_RUN) {
                break;
            }
            if (left > 0) {
                filled = pos;
            } else {
                left = 0;
            }
            uint16_t word = (uint16_t)(((uint32_t)left << 8) | v);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
            word = __builtin_bswap16(word);
#endif
            queue[write] = word;
            write = (uint16_t)((write + 1u) & (SEQ_DAC_ENTRIES - 1u));
            sent = v;
        }
        s->dac_filled = filled;
        s->dac_write = write;
        s->dac_sent = sent;
        if (i > 0u) {
            s->dac_value = dac[i - 1u].value;
        }
    }
    for (; i < count; i++) {
        ym_scsp_dac(s, dac[i].ym_sample, dac[i].value);
    }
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
    s->seq_time = dac_sample_in_frame(s, s->batch_set ? s->batch_ym : ym_sample_end);
    s->batch_set = false;
    s->seq_stalled = false;
    for (unsigned ch = 0; ch < 6u; ch++) {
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
    if (off) {
        reg_force(s, 0u, R_CTRL, (uint16_t)(s->slot[0][0] | CTRL_KEY_EXECUTE));
        s->slot[0][0] &= (uint16_t)~CTRL_KEY_EXECUTE;
        if (on) {
            seq_push(s, SEQ_DELAY, SEQ_KEY_DELAY);
        }
    }
    if (on) {
        for (unsigned ch = 0; ch < 6u; ch++) {
            for (unsigned op = 0; op < 4u; op++) {
                const unsigned slot = slot_of(op, ch);
                if (((s->key[ch] >> op) & 1u) && !s->slot_key[slot]) {
                    reg_write(s, slot, R_CTRL, CTRL_LOOP | CTRL_KEY_ON);
                    s->slot_key[slot] = 1u;
                }
            }
        }
        reg_force(s, 0u, R_CTRL, (uint16_t)(s->slot[0][0] | CTRL_KEY_EXECUTE));
        s->slot[0][0] &= (uint16_t)~CTRL_KEY_EXECUTE;
    }
    memset(s->key_on_edge, 0, sizeof(s->key_on_edge));

    dac_fill(s, dac_sample_at(s, ym_sample_end));
    dac_pace(s);
    seq_commit(s);
    s->frame_ym = ym_sample_end;
    s->frame_ring = dac_sample_at(s, ym_sample_end);
    s->dac_frames++;
}
