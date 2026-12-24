/*
 * SoR1's sound driver on the Saturn, Streamed mode, music only (M3.3-slice;
 * effects and Synthesized mode are M3.3-audio's).
 *
 * sor1_sound_driver ($072914) runs in the VBlank handler and keeps what the game
 * itself reads of the driver's work RAM: it empties the request queue at
 * $FFF00A-$FFF00C, and counts the fade at $FFF002-$FFF003, during which the game
 * takes no pause ($010D2E). Of the queue the request with the highest priority
 * wins ($072D08, the table at $072824). The CD work waits for
 * sor1_sat_sound_frame, after the frame's commit and outside the logic fiber.
 *
 *   $81-$91  music: AUDIO/S1_xx.ADP
 *   $E0      a fade of 16 steps of 5 frames, then silence
 *   $BD      an effect whose track turns the pause at $FFF007 on or off
 *   $A0-$DF  other effects and samples: counted
 *   others   from $E1: silence
 */
#include "sor1_sat.h"

#include "sat_audio.h"
#include "sor1_game.h"

enum {
    FADE = 0xFFF002, FADE_WAIT = 0xFFF003, PAUSED = 0xFFF007, QUEUE = 0xFFF00A,
    PRIORITIES = 0x072824, FIRST = 0x81, LAST_MUSIC = 0x91, LAST = 0xE8,
    FADE_STEPS = 16, FADE_FRAMES = FADE_STEPS * 5,
};

static enum { NOTHING, START, STOP, FADE_OUT, PAUSE } s_todo;
static uint8_t s_song;     /* START's */
static bool s_starting;
static sor1_sat_sound_stats_t s_stats;

static void silence(void) {
    sor1_w8(FADE, 0u);
    sor1_w8(FADE_WAIT, 0u);
    sor1_w8(PAUSED, 0u);
}

static uint8_t next_request(void) {
    uint8_t best = 0u, top = 0u;
    for (uint32_t i = 0; i < 3u; i++) {
        const uint8_t r = sor1_r8(QUEUE + i);
        sor1_w8(QUEUE + i, 0u);
        if (r < FIRST || r > LAST) continue;
        const uint8_t priority = sor1_data(PRIORITIES + r - FIRST, 1u)[0];
        if (priority < top) continue;
        top = priority;
        best = r;
    }
    return best;
}

static void request(uint8_t r) {
    if (r == 0u) return;
    if (r <= LAST_MUSIC) {
        silence(); /* $072EAA */
        s_todo = START;
        s_song = r;
    } else if (r == 0xE0u) {
        if (sor1_r8(FADE) != 0u) return;
        sor1_w8(FADE, FADE_STEPS);
        sor1_w8(FADE_WAIT, 4u);
        s_todo = FADE_OUT;
    } else if (r == 0xBDu) {
        sor1_w8(PAUSED, sor1_r8(PAUSED) != 0u ? 0u : 1u);
        s_todo = PAUSE;
    } else if (r >= 0xA0u && r < 0xE0u) {
        s_stats.effects++;
    } else if (r != 0xE2u) { /* $E2 ends the effects only */
        silence();
        s_todo = STOP;
    }
}

void sor1_sound_driver(uint32_t entry) {
    (void)entry;
    if (sor1_r8(FADE) == 0u) request(next_request());
    if (sor1_r8(FADE) == 0u) return;
    if (sor1_r8(FADE_WAIT) != 0u) {
        sor1_w8(FADE_WAIT, sor1_r8(FADE_WAIT) - 1u);
        return;
    }
    sor1_w8(FADE, sor1_r8(FADE) - 1u);
    if (sor1_r8(FADE) == 0u) silence();
    else sor1_w8(FADE_WAIT, 4u);
}

void sor1_sat_sound_frame(void) {
    static const char k_hex[] = "0123456789ABCDEF";
    char path[] = "AUDIO/S1_xx.ADP";
    switch (s_todo) {
    case START:
        path[9] = k_hex[s_song >> 4];
        path[10] = k_hex[s_song & 0xFu];
        s_starting = sat_audio_bgm_start(path);
        if (!s_starting) {
            sat_audio_bgm_stop();
            s_stats.music_missing++;
        }
        break;
    case STOP:
        sat_audio_bgm_stop();
        s_starting = false;
        break;
    case FADE_OUT:
        sat_audio_bgm_fade(FADE_FRAMES);
        break;
    case PAUSE:
        sat_audio_bgm_pause(sor1_r8(PAUSED) != 0u);
        break;
    default:
        break;
    }
    s_todo = NOTHING;
    sat_audio_update();
    if (!s_starting || sat_audio_bgm_state() == SAT_BGM_STARTING) return;
    s_starting = false;
    if (sat_audio_bgm_state() == SAT_BGM_PLAYING) {
        s_stats.music++;
    } else {
        sat_audio_bgm_stop();
        s_stats.music_missing++;
    }
}

const sor1_sat_sound_stats_t *sor1_sat_sound_stats(void) { return &s_stats; }
