#ifndef AUDIO_BENCH_CORE_H
#define AUDIO_BENCH_CORE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Audio cost benchmark core (EXP-0028), shared by the Saturn program and a
 * host build: replays a tools/audio/sound_window.py file through ymfm's
 * YM2612 and the project's SN76489 one guest frame at a time, at the
 * YM2612's own rate (clock / 144), and mixes 16-bit stereo.
 */
enum { AUDIO_MAX_FRAME_SAMPLES = 896 };

typedef struct {
    uint16_t fm;   /* YM2612 writes, DAC writes and FM samples */
    uint16_t psg;  /* PSG writes and samples */
    uint16_t mix;  /* mixing to 16-bit stereo */
} audio_ticks_t;

/* Returns 0, or a nonzero code if the window file is malformed. */
int audio_core_init(const uint8_t *window, uint32_t bytes);
uint32_t audio_core_frames(void);
/*
 * Render the next guest frame into `stereo` (left, right pairs); returns the
 * number of sample pairs. `now` reads a 16-bit timer for `ticks`.
 */
uint32_t audio_core_frame(int16_t *stereo, uint16_t (*now)(void), audio_ticks_t *ticks);
/* FNV-1a digest of every sample rendered so far. */
uint32_t audio_core_digest(void);

#ifdef __cplusplus
}
#endif

#endif /* AUDIO_BENCH_CORE_H */
