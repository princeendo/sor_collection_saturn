#ifndef SAT_AUDIO_H
#define SAT_AUDIO_H

/*
 * Dual-mode SCSP audio (master plan §3.2, §4).
 *
 * Streamed: the 68EC000 runs scsp_drv68k (tools/audio/scsp_drv68k.py),
 * which decodes a stereo IMA ADPCM .ADP stream (tools/pack/adp.py) into the
 * PCM rings that slots 0/1 loop over, and switches to the loop head at
 * 0x60000 at each loop end with no SH-2 involvement. The SH-2 streams the
 * body from CD without blocking a frame: the CD block plays the body's
 * sectors into its buffer, sat_audio_update moves the ready sectors into the
 * Low WRAM prefetch ring (0x002CF000, 128 KiB) and from there into the
 * Sound RAM FIFO (0x68000, 64 KiB). SFX.PAK's bank sits at 0x8000-0x5FFFF; SFX play
 * on slots 2-27 and PSG voices on 28-31, keyed by the SH-2.
 *
 * Synthesized: the retained ym_scsp.c layout with its sequencer
 * scsp_seq68k (§4.2); M0.3 sets the mode up, M2.3 drives it.
 *
 * Every mode change is a full sound reset (sat_hw_sound_start_with):
 * SNDOFF, DSP cleared, the mode's program and regions loaded, SNDON, the
 * 0x5351 handshake. Nothing carries over.
 *
 * The CD drive is shared: sat_pak_read and the switch staging reset the CD
 * block's selector, so stop the stream (sat_audio_bgm_stop) before them.
 */

#include <stdbool.h>
#include <stdint.h>

#include "sat_audio_layout.h"

typedef enum {
    SAT_AUDIO_STREAMED = 0,
    SAT_AUDIO_SYNTHESIZED = 1,
} sat_audio_mode_t;

/* SFX.PAK (tools/pack/sfx_pak.py; big-endian):
 *   0   "SFXP"
 *   4   u16 version (1), u16 count (<= SAT_SFX_MAX)
 *   8   u32 data_offset (sector-aligned), u32 data_bytes (<= 352 KiB)
 *   16  u32 CRC-32 of the data, u32 CRC-32 of bytes 0..19 and the entries
 *   24  entries of 16 bytes: u32 offset in the data, u32 samples,
 *       u16 pitch (SCSP OCT/FNS word), u8 flags (bit 0 loop, bit 1 16-bit),
 *       u8 level (DISDL 0-7), u32 loop start (samples)
 */
#define SAT_SFX_MAGIC   0x53465850u /* "SFXP" */
#define SAT_SFX_MAX     128u
#define SAT_SFX_LOOP    1u
#define SAT_SFX_16BIT   2u

typedef struct {
    uint32_t offset;
    uint32_t samples;
    uint16_t pitch;
    uint8_t flags;
    uint8_t level;
    uint32_t loop_start;
} sat_sfx_entry_t;

typedef struct {
    /* the 68EC000's mailbox counters (scsp_drv68k.py MB_*) */
    uint32_t playing;
    uint32_t wraps;
    uint32_t rejoins;
    uint32_t starves; /* Synthesized: register queue entries dropped */
    uint32_t late;    /* Synthesized: flushes that waited for queue room */
    uint32_t min_lead;
    uint32_t pos;
    /* SH-2 side */
    uint32_t fifo_min;        /* least FIFO fill seen after priming (bytes) */
    uint32_t cd_restarts;     /* CD play commands issued (one per pass, pack read and retry) */
    uint32_t sectors;         /* sectors moved from the CD block */
    uint32_t max_frame_sectors;
    uint32_t cd_errors;
    uint32_t start_frames;    /* sat_audio_update calls a sat_audio_bgm_start took, to its play command */
} sat_audio_status_t;

typedef struct {
    uint32_t tries;           /* SNDON handshake attempts (0: failed) */
    uint32_t bank_crc;        /* CRC-32 of the SFX bank read back from Sound RAM */
    uint32_t pak_crc;         /* SFX.PAK's data CRC */
    uint32_t bank_bytes;
} sat_audio_mode_report_t;

/* Locate SFX.PAK (path as sat_pak_find takes it) for Streamed mode loads. */
bool sat_audio_init(const char *sfx_pak_path);
/* Its effects; 0 when the last sat_audio_init failed. */
unsigned sat_audio_sfx_count(void);
/* Full sound reset into `mode`; Streamed loads SFX.PAK's bank. */
bool sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report);
sat_audio_mode_t sat_audio_mode(void);
/* CRC-32 of the SFX bank as it is in Sound RAM now. */
uint32_t sat_audio_bank_crc(void);

/*
 * Start a .ADP stream (Streamed mode): loads its header and loop head, then
 * primes the FIFO. `guard_changed` receives the bytes of Sound RAM
 * 0x68000-0x6803F (the FIFO's first 64) that changed while the loop head was copied (must be 0).
 */
bool sat_audio_bgm_play(const char *path, uint32_t *guard_changed);
/*
 * The same start without blocking a frame: finds the file and starts the
 * CD read; each sat_audio_update then moves a few sectors, checks the
 * header and loop head, copies the head into Sound RAM in pieces and
 * primes the FIFO, then starts the program (about 20 frames in all, most
 * of them the CD's seek). False: not in Streamed mode, or no such file.
 * A play that the CD refuses, or that brings no sectors, is tried again, here and
 * under the playing song, until the song is stopped.
 */
bool sat_audio_bgm_start(const char *path);
typedef enum {
    SAT_BGM_OFF,
    SAT_BGM_STARTING, /* sat_audio_bgm_start's steps under way */
    SAT_BGM_PLAYING,
    SAT_BGM_FAILED,   /* the last start found a bad header or head */
} sat_audio_bgm_state_t;
sat_audio_bgm_state_t sat_audio_bgm_state(void);
void sat_audio_bgm_stop(void);
/* Pause: the stream's slots off where they are (the CD read stops once the
 * ring is full); resume: on again from that point, after 512 samples of
 * silence. A start or stop while paused ends the pause. */
void sat_audio_bgm_pause(bool paused);
/* Fade the stream out over `frames` frames (steps of 1.5 dB), then stop it. */
void sat_audio_bgm_fade(unsigned frames);
/* The stream's level at once, `tl` units of 0.375 dB down (0 to 255), until the next play:
 * a fade whose steps the game's own driver counts (SoR1). */
void sat_audio_bgm_level(unsigned tl);
/* Once a frame: CD block -> prefetch ring -> FIFO. */
void sat_audio_update(void);
/* sat_pak_read with the CD shared with a playing or starting stream: the
 * stream pauses and resumes where it was (a starting one starts again). */
bool sat_audio_pak_read(uint32_t fad, uint32_t size, void *dst);
/* A pack read over frames (one at a time; false when one is in flight):
 * sat_audio_update moves its sectors while the stream holds 48 sectors and
 * 48 KiB, and gives the CD back below 64,000 B. Status: 1 in flight, 0 done,
 * -1 failed. Wait finishes it now; cancel drops it. */
bool sat_audio_pak_request(uint32_t fad, uint32_t size, void *dst);
int sat_audio_pak_status(void);
bool sat_audio_pak_wait(void);
void sat_audio_pak_cancel(void);
/* The least stream ring + FIFO bytes seen while a pack held the CD. */
uint32_t sat_audio_pak_buffer_min(void);
void sat_audio_status(sat_audio_status_t *out);
/* What went wrong with the disc and the music since the program's start, in at most 20 characters for a
 * pause menu; NULL: nothing. "R2 S1 8N 0100 0041": the music's play was tried again twice, the music
 * was silent once for want of data, and the first CD fault: its step (sat_cd.h; N: without the filter's range),
 * the block's answer and its flags. Or that the sound CPU stood still for half a second. */
const char *sat_audio_fault_line(void);

/* Key SFX `id` on the next SFX slot; pan -1 left, 0 centre, 1 right. */
bool sat_audio_sfx_play(unsigned id, int pan);
/* Key SFX `id` centred on the voice slot, replacing the voice playing. */
bool sat_audio_voice_play(unsigned id);
/*
 * A 68000 sound driver's YM2612 and PSG writes, turned into slot settings
 * once a frame by the flush (M2.3-audio). Streamed mode: the live effects,
 * YM channel 3 (SoR1: and 4) on slots 2 + 6k (3 + 6k) and the PSG slots (ym_scsp_init_direct),
 * ignored when the white noise does not fit the bank after SFX.PAK.
 * Synthesized mode: every channel through the sequencer (ym_scsp_init),
 * one flush per Genesis frame.
 */
void sat_audio_fx_ym(uint8_t port, uint8_t value);
void sat_audio_fx_reg(uint8_t part, uint8_t reg, uint8_t value); /* the same as two of these */
void sat_audio_fx_psg(uint8_t value);
void sat_audio_fx_flush(void);
/* Synthesized: play SFX.PAK entry `id` on the PCM slot, keyed at the next
 * flush in step with that frame's FM (SoR2's Z80 sample requests); false
 * in Streamed mode or without the bank. While its sample lasts (counted in
 * flushes) sat_audio_fx_sample_playing is true. */
bool sat_audio_fx_sample(unsigned id);
bool sat_audio_fx_sample_playing(void);
/* Cut the PCM slot's sample (SoR1's Z80 request $85), at the frame's flush, as a key: the last of the two wins. */
void sat_audio_fx_sample_stop(void);
/* PSG voice 0-2 (square) or 3 (noise): pitch is an SCSP OCT/FNS word;
 * level 0 keys it off, 1-7 is DISDL. */
void sat_audio_psg(unsigned voice, uint16_t pitch, unsigned level);

/* Decode-cost bench (Streamed, no stream playing): the 68EC000 decodes
 * `samples` stereo samples of the FIFO's contents flat out. Returns the
 * timer A overflows it took (256 samples each), 0 on failure. */
uint32_t sat_audio_bench(uint32_t samples);

#endif
