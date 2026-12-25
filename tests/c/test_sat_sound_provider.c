/* sat_sound_provider.c's audition rules against a stub sat_audio. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "sat_sound_provider.h"

static sat_audio_mode_t g_mode = SAT_AUDIO_STREAMED;
static unsigned g_resets, g_stops, g_frames, g_writes, g_voice = 99u, g_sample = 99u;
static bool g_refuse;
static char g_path[32];
static uint16_t g_synth = 0xFFFFu;
static unsigned g_silences;

bool sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *r) { (void)r; g_resets++; if (g_refuse) return false; g_mode = mode; return true; }
sat_audio_mode_t sat_audio_mode(void) { return g_mode; }
bool sat_audio_bgm_start(const char *path) { strcpy(g_path, path); return true; }
void sat_audio_bgm_stop(void) { g_stops++; }
bool sat_audio_voice_play(unsigned id) { g_voice = id; return true; }
bool sat_audio_fx_sample(unsigned id) { g_sample = id; return true; }
void sat_audio_fx_flush(void) { g_writes++; }
static unsigned g_updates;
void sat_audio_update(void) { g_updates++; }
static void synth_start(uint16_t r) { g_synth = r; g_silences += r == 0u; }
static uint16_t g_clock = 0xFF00u, g_tick;
static uint16_t clock(void) { return g_clock; }
static void synth_frame(void) { g_frames++; g_clock = (uint16_t)(g_clock + g_tick); }

static unsigned g_effect = 99u;
static void synth_effect(unsigned n) { g_effect = n; }

int main(void) {
    /* The effects come after the samples, with the driver only, which they start when no song has. */
    {
        const sat_sound_provider_t e = { "SoR1", "SOR1/SFX.PAK", NULL, 0u, 16u, synth_start, synth_frame, synth_effect, 47u };
        assert(!sat_sound_audition_sfx(&e, 16u) && sat_sound_audition_mode(SAT_AUDIO_SYNTHESIZED, NULL));
        assert(sat_sound_audition_sfx(&e, 15u) && g_sample == 15u && g_effect == 99u);
        assert(sat_sound_audition_sfx(&e, 62u) && g_effect == 46u && g_silences == 1u && !sat_sound_audition_sfx(&e, 63u));
        assert(sat_sound_audition_sfx(&e, 16u) && g_effect == 0u && g_silences == 1u);
        sat_sound_audition_frame(&e, clock);
        assert(g_frames == 1u);
        assert(sat_sound_audition_mode(SAT_AUDIO_STREAMED, NULL));
        g_silences = g_resets = g_frames = g_updates = 0u;
        g_synth = 0xFFFFu;
    }
    static const sat_sound_track_t tracks[] = { { "S2_00", 0x0100u }, { "S2_1B", 0x011Bu } };
    sat_sound_provider_t p = { "SoR2", "SOR2/SFX.PAK", tracks, 2u, 58u, synth_start, synth_frame, synth_effect, 54u };
    /* Streamed in Streamed mode: no reset, the stream's path. */
    assert(sat_sound_audition_track(&p, 1u, SAT_AUDIO_STREAMED));
    assert(g_resets == 0u && strcmp(g_path, "AUDIO/S2_1B.ADP") == 0);
    sat_sound_audition_frame(&p, clock);
    assert(g_frames == 0u && g_updates == 1u);
    g_path[0] = '\0';
    /* Synthesized: one full reset, the request, the driver each frame. */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED));
    assert(g_resets == 1u && g_synth == 0x0100u && g_path[0] == '\0');
    /* The first two ticks and their register writes in frames of their own. */
    g_writes = 0u;
    static const char k_frames[] = "wtwtwbb";
    for (unsigned i = 0; k_frames[i] != '\0'; i++) {
        const unsigned ticks = g_frames, writes = g_writes;
        sat_sound_audition_frame(&p, clock);
        assert(g_frames - ticks == (k_frames[i] != 'w') && g_writes - writes == (k_frames[i] != 't'));
    }
    /* A long tick's writes wait for the next frame; the driver misses none. */
    static const struct { uint16_t tick; unsigned writes; } k_long[] =
        { { 600u, 1u }, { 601u, 0u }, { 100u, 2u }, { 900u, 0u }, { 900u, 1u }, { 100u, 2u }, { 100u, 1u } };
    for (unsigned i = 0; i < sizeof(k_long) / sizeof(k_long[0]); i++) {
        const unsigned ticks = g_frames, writes = g_writes;
        g_tick = k_long[i].tick;
        sat_sound_audition_frame(&p, clock);
        assert(g_frames - ticks == 1u && g_writes - writes == k_long[i].writes);
    }
    assert(sat_sound_audition_sfx(&p, 57u) && g_sample == 57u && !sat_sound_audition_sfx(&p, 112u));
    /* A long tick's writes do not outlive its song. */
    g_tick = 900u;
    sat_sound_audition_frame(&p, clock);
    /* Stop silences the driver; another Synthesized track does so first, with no reset. */
    sat_sound_audition_stop(&p);
    assert(g_synth == 0u && g_silences == 1u && g_stops == 3u);
    assert(sat_sound_audition_track(&p, 1u, SAT_AUDIO_SYNTHESIZED) && g_resets == 1u && g_synth == 0x011Bu);
    assert(g_silences == 2u && g_stops == 4u);
    g_writes = 0u;
    sat_sound_audition_frame(&p, clock);
    assert(g_writes == 1u);
    /* Back to Streamed: a reset, and the driver stops running (7 frames: past
     * the song's first ones, some of which only write). */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_STREAMED) && g_resets == 2u);
    for (unsigned i = 0; i < 7u; i++) {
        sat_sound_audition_frame(&p, clock);
    }
    assert(g_frames == 12u && sat_sound_audition_sfx(&p, 5u) && g_voice == 5u);
    /* A reset asked for: also into the current mode, and the driver stops. */
    assert(sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED) && g_resets == 3u);
    assert(sat_sound_audition_mode(SAT_AUDIO_STREAMED, NULL) && g_resets == 4u);
    assert(sat_sound_audition_mode(SAT_AUDIO_STREAMED, NULL) && g_resets == 5u);
    for (unsigned i = 0; i < 7u; i++) {
        sat_sound_audition_frame(&p, clock);
    }
    assert(g_frames == 12u);
    /* A reset that fails starts nothing. */
    g_refuse = true;
    g_synth = 0xFFFFu;
    assert(!sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED) && g_synth == 0xFFFFu);
    g_refuse = false;
    /* Out of range, or no Synthesized hooks. */
    assert(!sat_sound_audition_track(&p, 2u, SAT_AUDIO_STREAMED));
    p.synth_start = NULL;
    assert(!sat_sound_audition_track(&p, 0u, SAT_AUDIO_SYNTHESIZED) && g_mode == SAT_AUDIO_STREAMED);
    printf("ALL test_sat_sound_provider CHECKS PASSED\n");
    return 0;
}
