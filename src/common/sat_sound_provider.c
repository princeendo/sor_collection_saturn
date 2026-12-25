/* Sound Room audition through a game's provider (sat_sound_provider.h). */
#include "sat_sound_provider.h"

#include <stddef.h>

static bool s_synth_on; /* the provider's driver runs each frame */
/* A tick with a new note and instrument on most channels takes up to about 1,800
 * FRT/128 ticks, a third of it for the register writes: over the Sound Room's
 * 1,500 a frame. The writes of a long one go out at the start of the next frame.
 * A song's first two ticks are always long: while s_halves counts down, odd frames
 * only write and even ones only run the driver (the song starts 3 frames later). */
#define LONG_TICK 600u
static bool s_held;
static uint8_t s_halves;

bool sat_sound_audition_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report) {
    s_synth_on = s_held = false;
    return sat_audio_set_mode(mode, report);
}

static bool to_mode(sat_audio_mode_t mode) {
    return sat_audio_mode() == mode || sat_sound_audition_mode(mode, NULL);
}

bool sat_sound_audition_track(const sat_sound_provider_t *p, unsigned track, sat_audio_mode_t mode) {
    if (track >= p->track_count || (mode == SAT_AUDIO_SYNTHESIZED && p->synth_start == NULL)) {
        return false;
    }
    sat_sound_audition_stop(p);
    if (!to_mode(mode)) {
        return false;
    }
    const sat_sound_track_t *const t = &p->tracks[track];
    if (mode == SAT_AUDIO_SYNTHESIZED) {
        p->synth_start(t->request);
        s_synth_on = true;
        s_halves = 5u;
        s_held = false;
        return true;
    }
    char path[] = "AUDIO/xxxxx.ADP";
    for (unsigned i = 0; i < 5u; i++) {
        path[6 + i] = t->name[i];
    }
    return sat_audio_bgm_start(path);
}

bool sat_sound_audition_sfx(const sat_sound_provider_t *p, unsigned id) {
    if (id >= p->sfx_count) {
        id -= p->sfx_count;
        if (id >= p->effect_count || p->synth_effect == NULL || sat_audio_mode() != SAT_AUDIO_SYNTHESIZED) {
            return false;
        }
        if (!s_synth_on) { /* no song yet */
            p->synth_start(0u);
            s_synth_on = true;
        }
        p->synth_effect(id);
        return true;
    }
    return sat_audio_mode() == SAT_AUDIO_SYNTHESIZED ? sat_audio_fx_sample(id) : sat_audio_voice_play(id);
}

void sat_sound_audition_stop(const sat_sound_provider_t *p) {
    sat_audio_bgm_stop();
    if (s_synth_on && p->synth_start != NULL) {
        p->synth_start(0u);
    }
}

void sat_sound_audition_frame(const sat_sound_provider_t *p, uint16_t (*clock)(void)) {
    const uint16_t t0 = clock();
    if (s_held) {
        sat_audio_fx_flush();
        s_held = false;
    }
    const bool on = s_synth_on && p->synth_frame != NULL;
    if (on && s_halves != 0u) {
        if ((s_halves-- & 1u) != 0u) {
            sat_audio_fx_flush();
        } else {
            p->synth_frame();
        }
        return;
    }
    if (on) {
        p->synth_frame();
        s_held = (uint16_t)(clock() - t0) > LONG_TICK;
    }
    if (!s_held) {
        sat_audio_fx_flush();
    }
    sat_audio_update();
}
