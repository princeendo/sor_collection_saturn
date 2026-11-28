#ifndef SATURN_PORT_SOUND_H
#define SATURN_PORT_SOUND_H

#include "md_bus.h"

/*
 * Game sound on the SCSP (EXP-0030).
 *
 * saturn_sound_start prepares the SCSP for src/audio/ym_scsp.c and starts
 * the sound CPU's register sequencer and DAC sample player (EXP-0031,
 * EXP-0033). It waits for the sequencer to report itself running, restarts
 * it if not, and returns the tries it took, or 0 if it never ran. SNDOFF and
 * SNDON are SMPC commands: call it before anything issues SMPC commands from
 * interrupts, such as the per-VBlank peripheral INTBACK (EXP-0034).
 *
 * saturn_sound_connect then connects the emulated system's sound writes and
 * DAC sample requests to it; call it after md_system_init. Call
 * saturn_sound_frame after every md_system_step_frame, shown or not: it
 * applies the frame's register changes and releases its DAC samples.
 * saturn_sound_status reads the sequencer's running word, time and queue
 * positions.
 */
enum { SATURN_SOUND_STATUS_WORDS = 6 };

/* Banked sample cache bytes that differ from the ROM, and the first offset
 * (EXP-0054). */
uint32_t saturn_sound_cache_check(const md_system_t *sys, uint32_t *first);

unsigned saturn_sound_start(void);
void saturn_sound_connect(md_system_t *sys);
void saturn_sound_frame(md_system_t *sys);
void saturn_sound_status(uint16_t out[SATURN_SOUND_STATUS_WORDS]);

/*
 * Sound pacing counts (EXP-0065): SCSP samples since the sound CPU started
 * as the SH-2 counted them at the last frame (32 bits), full queues waited
 * for, entries dropped, DAC timeline jumps forward and back, and forward
 * jumps from an underrun.
 */
typedef struct {
    uint32_t clock;
    uint32_t waits;
    uint32_t dropped;
    uint32_t jumps_fwd;
    uint32_t jumps_back;
    uint32_t underruns;
} saturn_sound_pacing_t;
void saturn_sound_pacing(saturn_sound_pacing_t *out);
/* Stop the sound CPU and silence every slot. */
void saturn_sound_stop(void);

#endif /* SATURN_PORT_SOUND_H */
