/* sat_sound_provider.c's audition rules against a stub sat_audio. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sat_sound_provider.h"

static sat_audio_mode_t g_mode = SAT_AUDIO_STREAMED;
static unsigned g_resets, g_stops, g_frames, g_voice = 99u, g_sample = 99u;
static char g_path[32];
static uint16_t g_synth = 0xFFFFu;

bool sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *r) { (void)r; g_mode = mode; g_resets++; return true; }
sat_audio_mode_t sat_audio_mode(void) { return g_mode; }
bool sat_audio_bgm_start(const char *path) { strcpy(g_path, path); return true; }
void sat_audio_bgm_stop(void) { g_stops++; }
bool sat_audio_voice_play(unsigned id) { g_voice = id; return true; }
bool sat_audio_fx_sample(unsigned id) { g_sample = id; return true; }
void sat_audio_fx_flush(void) {}
void sat_audio_update(void) {}
static void synth_start(uint16_t r) { g_synth = r; }
static void synth_frame(void) { g_frames++; }

int main(void) {
    static const sat_sound_track_t tracks[] = { { "S2_00", 0x0100u }, { "S2_1B", 0x011Bu } };
    sat_sound_provider_t p = { "SoR2", "SOR2/SFX.PAK", tracks, 2u, 58u, synth_start, synth_frame };
    /* Streamed in Streamed mode: no reset, the stream's path. */
    assert(sat_sound_audition_track(&p, 1u, SAT_AUDIO_STREAMED));
    assert(g_resets == 0u && strcmp(g_path, "AUDIO/S2_1B.ADP") == 0);
    sat_sound_audition_frame(&p);
    assert(g_frames == 0u);
    /* Synthesized: one full reset, the request, the driver each frame. */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED));
    assert(g_resets == 1u && g_synth == 0x0100u);
    sat_sound_audition_frame(&p);
    assert(g_frames == 1u);
    assert(sat_sound_audition_sfx(&p, 57u) && g_sample == 57u && !sat_sound_audition_sfx(&p, 58u));
    /* Another Synthesized track: no reset; the last is silenced first. */
    g_synth = 0xFFFFu;
    assert(sat_sound_audition_track(&p, 1u, SAT_AUDIO_SYNTHESIZED) && g_resets == 1u && g_synth == 0x011Bu);
    assert(g_stops == 3u);
    /* Back to Streamed: a reset, and the driver stops running. */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_STREAMED) && g_resets == 2u);
    sat_sound_audition_frame(&p);
    assert(g_frames == 1u && sat_sound_audition_sfx(&p, 5u) && g_voice == 5u);
    /* A reset asked for: also into the current mode, and the driver stops. */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED) && g_resets == 3u);
    assert(sat_sound_audition_mode(SAT_AUDIO_STREAMED, NULL) && g_resets == 4u);
    assert(sat_sound_audition_mode(SAT_AUDIO_STREAMED, NULL) && g_resets == 5u);
    sat_sound_audition_frame(&p);
    assert(g_frames == 1u);
    /* Out of range, or no Synthesized hooks. */
    assert(!sat_sound_audition_track(&p, 2u, SAT_AUDIO_STREAMED));
    p.synth_start = NULL;
    assert(!sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED) && g_mode == SAT_AUDIO_STREAMED);
    printf("ALL test_sat_sound_provider CHECKS PASSED\n");
    return 0;
}
