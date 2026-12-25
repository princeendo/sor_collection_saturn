/*
 * A game's Sound Room provider (M2.3-audio step 7, for M1.3-sound's
 * jukebox): what a game offers for audition, as data, plus its Synthesized
 * hooks. The audition calls below switch the audio mode with the full sound
 * reset (sat_audio_set_mode: SNDOFF, DSP clear, program and SFX.PAK reload,
 * 0x5351 handshake) whenever the mode asked for is not the current one.
 *
 *   Streamed track:    AUDIO/<name>.ADP through sat_audio_bgm_start
 *   PCM effect/voice:  SFX.PAK entry `id` (Streamed: the voice slot;
 *                      Synthesized: the PCM slot)
 *   Synthesized track: the provider's synth_start(request), then
 *                      synth_frame() once a frame (its sound driver)
 *
 * Run sat_sound_audition_frame once a frame outside any fiber (it may read
 * the CD).
 */
#ifndef SAT_SOUND_PROVIDER_H
#define SAT_SOUND_PROVIDER_H

#include <stdbool.h>
#include <stdint.h>

#include "sat_audio.h"

typedef struct {
    char name[6];     /* "S2_00": AUDIO/<name>.ADP */
    uint16_t request; /* the game's music request ($0100) */
} sat_sound_track_t;

typedef struct {
    const char *game;               /* "SoR2" */
    const char *sfx_pak;            /* SFX.PAK's path, as sat_audio_init takes it */
    const sat_sound_track_t *tracks;
    uint8_t track_count;
    uint8_t sfx_count;              /* SFX.PAK entries */
    /* Synthesized audition: NULL when this build cannot synthesize the
     * game's music (its driver or data are not linked or loaded). */
    void (*synth_start)(uint16_t request); /* 0: silence */
    void (*synth_frame)(void);
    /* The effects of the FM and PSG channels, played by the same driver over the song;
     * a build without the hooks has none. */
    void (*synth_effect)(unsigned effect); /* below effect_count */
    uint8_t effect_count;
} sat_sound_provider_t;

/* The full reset into `mode`, also when it is the current one (the first call
 * of a program that has not loaded sound yet); `report` may be NULL. */
bool sat_sound_audition_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report);
/* Play `track` in `mode`; false when the mode switch or the start fails, or
 * the provider has no Synthesized hooks. */
bool sat_sound_audition_track(const sat_sound_provider_t *p, unsigned track, sat_audio_mode_t mode);
/* Play SFX.PAK entry `id` in the current mode; in Synthesized mode the effects follow the entries. */
bool sat_sound_audition_sfx(const sat_sound_provider_t *p, unsigned id);
void sat_sound_audition_stop(const sat_sound_provider_t *p);
/* `clock` is the free-running timer (FRT/128) that says how long the driver's
 * tick took. */
void sat_sound_audition_frame(const sat_sound_provider_t *p, uint16_t (*clock)(void));

#endif
