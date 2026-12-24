/* Sound Room audition through a game's provider (sat_sound_provider.h). */
#include "sat_sound_provider.h"

#include <stddef.h>

static bool s_synth_on; /* the provider's driver runs each frame */

bool sat_sound_audition_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report) {
    s_synth_on = false;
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
        return false;
    }
    return sat_audio_mode() == SAT_AUDIO_SYNTHESIZED ? sat_audio_fx_sample(id) : sat_audio_voice_play(id);
}

void sat_sound_audition_stop(const sat_sound_provider_t *p) {
    sat_audio_bgm_stop();
    if (s_synth_on && p->synth_start != NULL) {
        p->synth_start(0u);
    }
}

void sat_sound_audition_frame(const sat_sound_provider_t *p) {
    if (s_synth_on && p->synth_frame != NULL) {
        p->synth_frame();
    }
    sat_audio_fx_flush();
    sat_audio_update();
}
