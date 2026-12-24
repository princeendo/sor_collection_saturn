/* sor1_sat_sound.c against a stub sat_audio: a pause pressed while the music is still
 * starting holds the music once it plays (M3.3-slice review, round 1); starves and CD errors
 * add up over songs, though sat_audio counts each song from 0 (M3.3-load). */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../../src/sor1/saturn/sor1_sat_sound.c"

static bool g_on, g_paused, g_starting;
static sat_audio_status_t g_status;

bool sat_audio_bgm_start(const char *path) {
    assert(path[9] == '8' && path[10] == '1');
    g_on = g_paused = false;
    g_starting = true;
    memset(&g_status, 0, sizeof g_status);
    return true;
}
void sat_audio_bgm_stop(void) { g_on = g_starting = g_paused = false; }
void sat_audio_bgm_fade(unsigned frames) { (void)frames; }
/* As sat_audio.c: nothing before the stream is on. */
void sat_audio_bgm_pause(bool paused) { if (g_on) g_paused = paused; }
void sat_audio_update(void) {}
void sat_audio_status(sat_audio_status_t *out) { *out = g_status; }
sat_audio_bgm_state_t sat_audio_bgm_state(void) {
    return g_on ? SAT_BGM_PLAYING : g_starting ? SAT_BGM_STARTING : SAT_BGM_OFF;
}
const uint8_t *sor1_data(uint32_t addr, uint32_t len) {
    static const uint8_t k_same = 1u;
    (void)addr;
    (void)len;
    return &k_same;
}

static void frame(uint8_t ask) {
    sor1_w8(0xFFF00Au, ask);
    sor1_sound_driver(0u);
    sor1_sat_sound_frame();
}

int main(void) {
    frame(0x81u);
    frame(0xBDu); /* pause: the stream is not on yet */
    assert(sor1_r8(0xFFF007u) == 1u && !g_paused);
    g_on = true;
    g_starting = false;
    frame(0u);
    assert(g_paused && sor1_sat_sound_stats()->music == 1u);
    frame(0xBDu);
    assert(!g_paused);
    frame(0xBDu);
    assert(g_paused);
    frame(0x81u); /* a new song ends the pause */
    g_on = true;
    frame(0u);
    assert(!g_paused);
    g_status.starves = 2u;
    frame(0u);
    g_status.starves = 3u;
    g_status.cd_errors = 1u;
    frame(0x81u); /* counted in the frame that starts the next song */
    g_status.cd_errors = 1u; /* the next song's first */
    g_status.starves = 1u;
    frame(0u);
    frame(0u);
    frame(0u);
    assert(sor1_sat_sound_stats()->starves == 4u && sor1_sat_sound_stats()->cd_errors == 2u);
    puts("sor1_sat_sound: ok");
    return 0;
}
