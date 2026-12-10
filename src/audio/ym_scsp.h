#ifndef MDRT_YM_SCSP_H
#define MDRT_YM_SCSP_H

#include <stdbool.h>
#include <stdint.h>

/*
 * Mega Drive sound on the Saturn SCSP's own FM (EXP-0029). YM2612 register
 * writes, SN76489 writes and DAC samples are collected during a guest frame
 * and turned into SCSP slot settings at its end, so the SH-2 only keeps
 * registers; the SCSP generates every sample.
 *
 * After ym_scsp_init the caller starts the sound CPU (EXP-0031): a small
 * 68000 sequencer in sound RAM (tools/audio/scsp_seq68k.py) applies each
 * frame's slot changes when the SCSP clock reaches the frame's time on the
 * DAC ring's timeline, so FM and PSG changes stay in step with DAC samples
 * however late or early the SH-2 finishes a frame.
 *
 *  - Each YM operator is one slot playing a 1,024-sample sine loop with
 *    the SCSP's short-wave read mask, so phase modulation wraps inside it.
 *    Operator stage k of channel c is slot 6k + c: a modulator is six slots
 *    ahead, so the SCSP sound stack holds its output for the current sample.
 *    Feedback reads the operator's own last two outputs, as the YM2612 does.
 *  - Modulation level 13 matches the YM's operator modulation (output / 2
 *    added to a 1,024-step phase) with 16-bit SCSP samples; feedback level
 *    FB uses MDL = FB + 4. TL doubles; sustain level becomes DL; rates are
 *    converted for the SCSP's 44.1 kHz envelope clock with the YM key scaling
 *    applied here.
 *  - The DAC streams 8-bit samples through a ring in sound RAM at 44,100 Hz,
 *    holding the last value between writes, about 41 ms ahead of playback.
 *    The SH-2 queues one event per change of value; the sequencer fills the
 *    ring (EXP-0032).
 *    A silent slot running at 128x speed is a clock: its monitored play
 *    position advances one step per 32 SCSP samples. The sequencer counts
 *    the steps and publishes SCSP time; each flush reads it and keeps the
 *    ring's lead between bounds.
 *  - PSG tones play a square loop; noise plays the SN76489 shift register
 *    sequence from sound RAM at its shift rate.
 *
 * Not modelled yet: LFO (AM/PM), SSG-EG, timers.
 */
typedef struct {
    /* 16-bit write to the SCSP register space (offset 0x000-0xEFF). */
    void (*reg16)(void *ctx, uint32_t offset, uint16_t value);
    /* 16-bit read of sound RAM at a byte offset (the sequencer's state). */
    uint16_t (*ram_read16)(void *ctx, uint32_t offset);
    /* Writes to sound RAM at a byte offset. */
    void (*ram8)(void *ctx, uint32_t offset, uint8_t value);
    void (*ram16)(void *ctx, uint32_t offset, uint16_t value);
    /* Wait at least one SCSP sample (23 microseconds): before the sound CPU
     * runs, and while its queue is full. */
    void (*wait_sample)(void *ctx);
    void *ctx;
    /*
     * Optional direct view of sound RAM (big-endian, as the SH-2 sees it):
     * when set, DAC events are written through it in single 32-bit stores
     * instead of two ram16 calls.
     */
    volatile uint8_t *ram;
} ym_scsp_io_t;

enum {
    YM_SCSP_DAC_RING = 4096,     /* bytes (8-bit samples) */
    YM_SCSP_DAC_RATE = 44100,
    YM_SCSP_ZRAM = 0x2000,       /* Z80 RAM */
    /* Banked DAC samples (EXP-0054): 32 KiB ROM banks cached in sound RAM,
     * sent in chunks as samples first use them. */
    YM_SCSP_DAC_BANKS = 8,
    YM_SCSP_BANK = 0x8000,
    YM_SCSP_BANK_CHUNK = 256,
};

/* ym_scsp_dac_play's `bank` for a sample in Z80 RAM. */
#define YM_SCSP_DAC_LOCAL UINT32_C(0xFFFFFFFF)

typedef struct {
    ym_scsp_io_t io;
    /* YM2612 */
    uint8_t regs[2][256];
    uint8_t addr[2];
    uint8_t fnum_hi[2][4];       /* $A4-$A6 and $AC-$AE latches */
    uint16_t block_fnum[6];
    uint16_t ch3_block_fnum[3];  /* special mode: $A9/$AD, $AA/$AE, $A8/$AC */
    uint8_t key[6];              /* operator key bits, O1..O4 in bits 0..3 */
    uint8_t key_on_edge[6];      /* key-ons seen this frame */
    uint8_t dirty;               /* channels whose slot settings changed */
    bool dac_enable;
    uint8_t dac_value;
    /* SN76489 */
    uint16_t psg_period[3];
    uint8_t psg_noise;
    uint8_t psg_atten[4];
    uint8_t psg_latch;
    bool psg_dirty;
    /* Each PSG slot's last period (tones) or 32 * shift period (noise),
     * 0 when silent, and its pitch word: unchanged ones skip the 64-bit
     * conversion (EXP-0073). */
    uint32_t psg_units[4];
    uint16_t psg_pitch[4];
    /* Each FM slot's last phase step, to skip unchanged pitch conversions. */
    uint32_t step[24];
    /* Slot registers as last written (words 0-11 of 32 slots). */
    uint16_t slot[32][12];
    uint8_t slot_key[32];
    /* DAC ring: next sample to fill, as an absolute 22,050 Hz sample count,
     * and the offset from guest time to ring time. */
    uint32_t dac_filled;
    int32_t dac_shift;
    /* DAC queue (EXP-0033): our write index and its last read index seen
     * (the Z80 RAM bytes the sound CPU has are in ym_scsp.c). */
    uint16_t dac_write;
    uint16_t dac_read;
    /* The ROM bank in each cache slot (its 68000 address + 1; 0: none),
     * its chunks sent, and the slot to reuse next. */
    uint32_t bank_tag[YM_SCSP_DAC_BANKS];
    uint8_t bank_sent[YM_SCSP_DAC_BANKS][YM_SCSP_BANK / YM_SCSP_BANK_CHUNK / 8];
    uint8_t bank_next;
    int32_t dac_lead_avg;        /* average lead at flush, x16 */
    /* Ring sample at the YM sample where the current frame started: DAC
     * events convert their offset from it in 32 bits (EXP-0029). */
    uint32_t frame_ym;
    uint32_t frame_ring;
    /* SCSP samples since the DAC started, from the sequencer's clock. The
     * DAC ring plays one sample per SCSP sample. */
    uint32_t scsp_now;
    uint16_t seq_now;            /* the sequencer's last published time */
    /* Sequencer queue: our write index, its last read index seen, the time
     * of entries being queued, and the samples this frame may still wait
     * for queue space. */
    bool seq_running;
    bool seq_resync;             /* entries dropped: send all slots again */
    uint16_t seq_write;
    uint16_t seq_read;
    uint16_t seq_wait_left;
    uint32_t seq_time;
    /* Pacing counts (EXP-0065): full queues waited for, entries dropped
     * (either queue), DAC timeline jumps forward (lead below DAC_MIN_LEAD)
     * and back (above DAC_MAX_LEAD), and forward jumps from below zero
     * (the ring played samples not yet filled). */
    uint32_t seq_waits;
    uint32_t seq_dropped;
    uint32_t dac_jumps_fwd;
    uint32_t dac_jumps_back;
    uint32_t dac_underruns;
    /* YM sample of the frame's first sound write (ym_scsp_at). */
    uint32_t batch_ym;
    bool batch_set;
    uint32_t dac_frames;         /* frames flushed */
    /* Which FM channels map to slots (stage k of channel c on 6k + c), the
     * first of the four PSG slots, the slot whose control word carries each
     * key execute, and the noise tables' start addresses. */
    uint8_t fm_mask;
    uint8_t psg_slot;
    uint8_t exec_slot;
    bool direct;                 /* ym_scsp_init_direct */
    uint32_t noise_sa;
    uint32_t periodic_sa;
} ym_scsp_t;

/*
 * ym_scsp_init_direct's Sound RAM and slots: the FM channels in fm_mask
 * (their slots 6k + c), PSG on psg_slot..psg_slot + 3 (noise last), the
 * 1,024-sample sine (below 0x10000), the PSG square (already in Sound RAM)
 * and the two noise tables, which this writes.
 */
typedef struct {
    uint8_t fm_mask;
    uint8_t psg_slot;
    uint32_t sine;
    uint32_t square;
    uint32_t periodic;           /* 16 bytes */
    uint32_t noise;              /* YM_SCSP_NOISE_BYTES */
} ym_scsp_direct_t;

enum { YM_SCSP_SINE_BYTES = 2048, YM_SCSP_PERIODIC_BYTES = 16, YM_SCSP_NOISE_BYTES = 57337 };

void ym_scsp_init(ym_scsp_t *s, const ym_scsp_io_t *io);
/*
 * Without the sequencer, DAC or clock (Streamed mode's live effects,
 * M2.3-audio): only the slots in `d` are written, straight to the SCSP at
 * each flush, while another program owns the rest. ym_scsp_dac and
 * ym_scsp_dac_play must not be called; the flush's sample count is unused.
 */
void ym_scsp_init_direct(ym_scsp_t *s, const ym_scsp_io_t *io, const ym_scsp_direct_t *d);
/* A YM2612 port write (port 0-3). */
void ym_scsp_write(ym_scsp_t *s, uint8_t port, uint8_t value);
/*
 * A register write by another master (the Z80 driver's own $2B and $B6
 * writes, EXP-0054): it leaves the 68000's address latches as they were.
 */
void ym_scsp_reg(ym_scsp_t *s, unsigned part, uint8_t reg, uint8_t value);
void ym_scsp_psg_write(ym_scsp_t *s, uint8_t value);
/*
 * A DAC sample at `ym_sample`, YM2612 output samples (clock / 144) from the
 * start; samples must arrive in time order, before the flush of their frame.
 */
void ym_scsp_dac(ym_scsp_t *s, uint32_t ym_sample, uint8_t value);
/*
 * A sample request to the Streets of Rage Z80 DAC driver (md_dac), made
 * `frame_mclk` master clocks into the current frame: the sound CPU decodes
 * the sample from its delta table at Z80 address `ptr`, `len` bytes in all,
 * at the driver's rate for `delay` (EXP-0033). `len` 0 stops playback.
 * With `bank` YM_SCSP_DAC_LOCAL, `data` is the 8 KiB of Z80 RAM and changed
 * sample bytes are sent along. Otherwise `data` is the 32 KiB ROM bank at
 * Z80 $8000 and `bank` its 68000 address: the bank is cached in sound RAM
 * and the sample's chunks sent on first use (EXP-0054).
 */
void ym_scsp_dac_play(ym_scsp_t *s, uint32_t frame_mclk, const uint8_t *data, uint32_t bank,
    uint16_t ptr, uint16_t len, uint8_t delay);
/*
 * After ym_scsp_flush (Synthesized): key PCM `slot` (one ym_scsp leaves
 * free, such as 31) off, set its words 1-11 (`words[0]` unused) and key it
 * on with `ctrl` a moment later, at the flushed frame's time, so a sample
 * starts in step with that frame's FM changes. Committed at once.
 */
void ym_scsp_slot_key(ym_scsp_t *s, unsigned slot, uint16_t ctrl, const uint16_t words[12]);
/*
 * The time of the sound writes that follow, in YM2612 samples from the
 * start. The frame's first such time places its register changes; without
 * one they take effect at the frame's end.
 */
void ym_scsp_at(ym_scsp_t *s, uint32_t ym_sample);
/* End of guest frame: queue this frame's changes. `ym_sample_end` is the
 * YM2612 sample count at the end of the frame. */
void ym_scsp_flush(ym_scsp_t *s, uint32_t ym_sample_end);

/*
 * Compare the banked sample cache with the ROM (EXP-0054): every chunk sent
 * is read back from sound RAM. `rom` is the cartridge. Returns the number of
 * differing bytes and sets *first to the sound RAM offset of the first.
 */
uint32_t ym_scsp_dac_cache_check(const ym_scsp_t *s, const uint8_t *rom, uint32_t rom_size,
    uint32_t *first);


/* Conversions, exposed for tests. */
/* SCSP OCT (signed, -8..7) and FNS for a YM phase step on the sine loop. */
void ym_scsp_pitch(uint32_t phase_step, int *oct, unsigned *fns);
/* SCSP 5-bit rate for a YM effective rate (0-63). */
unsigned ym_scsp_rate(unsigned ym_rate);

#endif /* MDRT_YM_SCSP_H */
