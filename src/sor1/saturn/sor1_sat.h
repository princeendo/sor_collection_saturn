#ifndef SOR1_SAT_H
#define SOR1_SAT_H

/*
 * SoR1's Saturn platform layer (M3.3-slice). It uses SoR2's renderer
 * (src/sor2/render, fed by the VDP port decoder, so nothing in it is SoR2's
 * game), device answers (sor2_sat_io.c) and probe layout (sor2_sat.h, so that
 * tools/saturn/sor2_slice_run.sh and sor2_slice_probe.py read SOR1.BIN too).
 */

#include <stdint.h>

/* The frame's sound work, outside the logic fiber: act on the music requests the
 * driver's frame took, then move the stream. */
void sor1_sat_sound_frame(void);

typedef struct {
    uint32_t music;         /* requests whose stream started playing */
    uint32_t music_missing; /* whose stream did not */
    uint32_t effects;       /* effect and sample requests: counted, not played (M3.3-audio) */
} sor1_sat_sound_stats_t;
const sor1_sat_sound_stats_t *sor1_sat_sound_stats(void);

#endif
