#ifndef SAT_AUDIO_LAYOUT_H
#define SAT_AUDIO_LAYOUT_H

/*
 * SCSP Sound RAM and slot ownership per audio mode (master plan §3.2). Each
 * mode has its own layout; only 0x00000-0x00FFF (vectors, program from
 * 0x0400, mailbox at 0x0F00) is common. A mode change is a full sound reset
 * (sat_audio_set_mode). tests/c/test_sat_audio_layout.c checks that no two
 * regions or slot ranges of one layout overlap. Host-includable (no Yaul).
 */

#include <stdint.h>

typedef struct {
    const char *name;
    uint32_t start; /* Sound RAM offset */
    uint32_t end;   /* exclusive */
} sat_audio_region_t;

typedef struct {
    const char *name;
    uint8_t first;
    uint8_t last; /* inclusive */
} sat_audio_slots_t;

/* Streamed (program scsp_drv68k; tools/audio/scsp_drv68k.py). */
#define SAT_AUDIO_DRV_MAILBOX   0x00F00u
#define SAT_AUDIO_PSG_WAVES     0x01000u
#define SAT_AUDIO_PSG_SQUARE    0x01000u /* 32 16-bit samples */
#define SAT_AUDIO_PSG_SQUARE_N  32u
/* Live effects (ym_scsp_init_direct, M2.3-audio): the FM sine, the PSG
 * periodic noise, and the white noise in the SFX bank after SFX.PAK's data. */
#define SAT_AUDIO_FX_PERIODIC   0x01040u /* 16 bytes */
#define SAT_AUDIO_FX_SINE       0x01800u /* 1,024 16-bit samples */
#define SAT_AUDIO_FX_NOISE_BYTES 57337u
#define SAT_AUDIO_RING_L        0x02000u /* + one guard sample at 0x04000 */
#define SAT_AUDIO_RING_R        0x04100u /* + one guard sample at 0x06100 */
#define SAT_AUDIO_RING_SAMPLES  4096u
#define SAT_AUDIO_TABLE         0x06200u
#define SAT_AUDIO_TABLE_BYTES   (89u * 64u)
#define SAT_AUDIO_SFX_BANK      0x08000u
#define SAT_AUDIO_SFX_BANK_END  0x60000u /* 352 KiB (M2.1b: SoR2 needs 280,526 B) */
#define SAT_AUDIO_LOOP_HEAD     0x60000u
#define SAT_AUDIO_LOOP_HEAD_END 0x68000u
#define SAT_AUDIO_FIFO          0x68000u /* to 0x77FFF */
#define SAT_AUDIO_PAUSE_SCRATCH 0x78000u /* the stream's lead at a pause, to 0x7BFFF; 0x7C000-0x7FFFF unused */
#define SAT_AUDIO_FIFO_BYTES    0x10000u

#define SAT_AUDIO_BGM_SLOT_L    0u
#define SAT_AUDIO_BGM_SLOT_R    1u
#define SAT_AUDIO_SFX_SLOT0     2u
#define SAT_AUDIO_SFX_SLOTS     26u /* 2-27 */
#define SAT_AUDIO_VOICE_SLOT    27u /* sat_audio_voice_play: one voice at a time */
#define SAT_AUDIO_PSG_SLOT0     28u /* 28-30 tones, 31 noise */
/* The live effects' FM channel: YM channel 3 (index 2), stage k on slot
 * 2 + 6k (2, 8, 14, 20), inside the SFX range: SoR2 keys PCM only on the
 * voice slot, so they are free; a game that plays both must not use them. */
#define SAT_AUDIO_FX_FM_CH      2u
/* The channels taken, a bit each. SoR1's effects also use YM channel 4 (slots 3, 9, 15, 21):
 * its program is built with 0xC (saturn/disc/Makefile). */
#ifndef SAT_AUDIO_FX_FM_MASK
#define SAT_AUDIO_FX_FM_MASK    (1u << SAT_AUDIO_FX_FM_CH)
#endif

static const sat_audio_region_t k_sat_audio_streamed_regions[] = {
    { "vectors", 0x00000u, 0x00400u },
    { "scsp_drv68k + stack", 0x00400u, 0x00F00u },
    { "mailbox", 0x00F00u, 0x01000u },
    { "PSG square", SAT_AUDIO_PSG_SQUARE, SAT_AUDIO_PSG_SQUARE + 2u * SAT_AUDIO_PSG_SQUARE_N },
    { "periodic noise", SAT_AUDIO_FX_PERIODIC, SAT_AUDIO_FX_PERIODIC + 16u },
    { "FM sine", SAT_AUDIO_FX_SINE, SAT_AUDIO_FX_SINE + 2048u },
    { "left PCM ring + guard", SAT_AUDIO_RING_L, SAT_AUDIO_RING_L + 2u * SAT_AUDIO_RING_SAMPLES + 2u },
    { "right PCM ring + guard", SAT_AUDIO_RING_R, SAT_AUDIO_RING_R + 2u * SAT_AUDIO_RING_SAMPLES + 2u },
    { "decode table", SAT_AUDIO_TABLE, SAT_AUDIO_TABLE + SAT_AUDIO_TABLE_BYTES },
    { "SFX bank (SFX.PAK, then the white noise)", SAT_AUDIO_SFX_BANK, SAT_AUDIO_SFX_BANK_END },
    { "loop head", SAT_AUDIO_LOOP_HEAD, SAT_AUDIO_LOOP_HEAD_END },
    { "input FIFO", SAT_AUDIO_FIFO, SAT_AUDIO_FIFO + SAT_AUDIO_FIFO_BYTES },
    { "pause scratch", SAT_AUDIO_PAUSE_SCRATCH, SAT_AUDIO_PAUSE_SCRATCH + 4u * SAT_AUDIO_RING_SAMPLES },
};

static const sat_audio_slots_t k_sat_audio_streamed_slots[] = {
    { "BGM", 0u, 1u },
    { "SFX", 2u, 27u },
    { "PSG", 28u, 31u },
};

/* Synthesized (ym_scsp.c with scsp_seq68k: src/audio/ym_scsp.c). A game
 * either caches Genesis DAC banks (ym_scsp_dac_play) or, like SoR2's native
 * driver, plays SFX.PAK's decoded samples on the PCM slot. */
#define SAT_AUDIO_SYNTH_SFX_BANK 0x20000u
#define SAT_AUDIO_SYNTH_SFX_END  0x80000u
#define SAT_AUDIO_SYNTH_PCM_SLOT 31u
static const sat_audio_region_t k_sat_audio_synth_regions[] = {
    { "vectors", 0x00000u, 0x00400u },
    { "scsp_seq68k + stack", 0x00400u, 0x00F00u },
    { "control + DAC state", 0x00F00u, 0x01000u },
    { "sine wave", 0x01000u, 0x01800u },
    { "square wave", 0x01800u, 0x01840u },
    { "periodic noise", 0x01900u, 0x01910u },
    { "white noise", 0x03000u, 0x03000u + 57337u },
    { "register queue", 0x11000u, 0x13000u },
    { "DAC queue", 0x13000u, 0x14000u },
    { "Z80 RAM mirror", 0x14000u, 0x16000u },
    { "DAC ring + spill", 0x16000u, 0x18000u },
    { "DAC bank cache, or SFX.PAK", SAT_AUDIO_SYNTH_SFX_BANK, SAT_AUDIO_SYNTH_SFX_END },
};

static const sat_audio_slots_t k_sat_audio_synth_slots[] = {
    { "FM", 0u, 23u },
    { "DAC", 24u, 24u },
    { "PSG", 25u, 28u },
    { "clock", 29u, 29u },
    { "zero input", 30u, 30u },
    { "PCM (SFX.PAK)", SAT_AUDIO_SYNTH_PCM_SLOT, SAT_AUDIO_SYNTH_PCM_SLOT },
};

#endif
