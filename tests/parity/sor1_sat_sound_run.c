/*
 * sor1_sound_run.c with the Saturn's sound layer (src/sor1/saturn/sor1_sat_sound.c) around the
 * native driver, over a stub sat_audio: the whole native game's work RAM, the driver's memory
 * included, is compared with the reference's after every tick, and the driver's writes as there.
 *
 * The layer answers $A01FF6 from its own count of frames. Each answer is compared with the
 * reference's Z80, and counted when it differs; the driver then gets the reference's, so that
 * one difference does not end the run.
 *
 * In Streamed the driver's memory also says which key writes reach the SCSP (a channel that an
 * effect has taken), and the stream's level and pause; its addresses are written out here.
 *
 * SOUND_MODE=synth runs the layer in Synthesized mode. SOUND_LOG=FILE lists what it asks of
 * sat_audio, a line each: the tick, and song, stop, voice, sample, or an effect channel's key on.
 */
#define SOR1_SAT_SOUND_RUN
#include "sor1_sound_run.c"

#include "sat_audio.h"

static const sor1_snd_io_t *s_layer;
static unsigned long s_answers, s_wrong_answers;
static FILE *s_log;
static sat_audio_mode_t s_stub_mode;
static bool s_stub_on, s_stub_paused;
static unsigned s_stub_level, s_passed;

static void both_ym(void *c, uint8_t part, uint8_t reg, uint8_t v) {
    native_ym(c, part, reg, v);
    s_passed = 0u;
    s_layer->ym(c, part, reg, v);
    if (s_stub_mode == SAT_AUDIO_STREAMED && part == 0u && reg == 0x28u) {
        const unsigned channel = v & 7u;
        const uint32_t track = channel == 2u ? 0xFFF0A0u : channel == 4u ? 0xFFF0D0u : 0u;
        const bool taken = track != 0u && (sor1_r8(track) & 1u) != 0u;
        /* a key off always passes */
        if (s_passed != ((v & 0xF0u) == 0u || taken ? 1u : 0u)) sound_bad("a key write passed, or not, to channel", channel, s_passed, taken);
    }
}
static void both_psg(void *c, uint8_t v) { native_psg(c, v); s_layer->psg(c, v); }
static void both_w8(void *c, uint16_t a, uint8_t v) { native_z80_w8(c, a, v); s_layer->z80_w8(c, a, v); }
static uint8_t both_r8(void *c, uint16_t a) {
    const uint8_t want = native_z80_r8(c, a);
    s_answers++;
    if ((want != 0u) != (s_layer->z80_r8(c, a) != 0u)) {
        s_wrong_answers++;
        printf("tick %lu: $A01FF6 is %02X on the reference\n", s_ticks, want);
    }
    return want;
}
static void layer_io(const sor1_snd_io_t *io) {
    static const sor1_snd_io_t both = { both_ym, both_psg, both_w8, both_r8, NULL };
    s_layer = io;
    sor1_snd_set_io(&both);
}

#define sor1_snd_set_io layer_io
#define sor1_sound_driver layer_sound_driver
#define s_calls s_layer_calls

#include LAYER /* src/sor1/saturn/sor1_sat_sound.c */
#undef s_calls

#undef sor1_sound_driver
#undef sor1_snd_set_io

static void event(const char *what, unsigned value) {
    if (s_log != NULL) fprintf(s_log, "%lu %s %02X\n", s_ticks, what, value);
}
sat_audio_mode_t sat_audio_mode(void) { return s_stub_mode; }
bool sat_audio_set_mode(sat_audio_mode_t m, sat_audio_mode_report_t *r) { (void)m; (void)r; return false; }
bool sat_audio_bgm_start(const char *path) {
    event("song", (unsigned)strtoul(path + 9, NULL, 16));
    s_stub_level = 0u;
    return s_stub_on = true;
}
void sat_audio_bgm_stop(void) { event("stop", 0u); s_stub_on = false; }
sat_audio_bgm_state_t sat_audio_bgm_state(void) { return s_stub_on ? SAT_BGM_PLAYING : SAT_BGM_OFF; }
void sat_audio_bgm_level(unsigned tl) { event("level", tl); s_stub_level = tl; }
void sat_audio_bgm_pause(bool paused) {
    if (paused != s_stub_paused) event("pause", paused);
    s_stub_paused = paused;
}
uint16_t sat_hw_frt(void) { return 0u; }
void sat_audio_update(void) {}
void sat_audio_status(sat_audio_status_t *out) { memset(out, 0, sizeof *out); }
void sat_audio_fx_flush(void) {}
bool sat_audio_fx_sample(unsigned id) { event("sample", id); return true; }
void sat_audio_fx_sample_stop(void) {}
bool sat_audio_voice_play(unsigned id) { event("voice", id); return true; }
void sat_audio_fx_psg(uint8_t v) { (void)v; }
void sat_audio_fx_reg(uint8_t part, uint8_t reg, uint8_t v) {
    s_passed++;
    if (part == 0u && reg == 0x28u && v >= 0x10u && (s_stub_mode == SAT_AUDIO_STREAMED || (v & 7u) == 2u)) event("key", v & 7u);
}

static uint32_t song_voices(uint8_t song) {
    if (song == 0u) return 0u;
    const uint32_t at = sor1_be32(sor1_data(0x07288Cu + 4u * (song - 0x81u), 4u));
    return at + sor1_be16(sor1_data(at, 2u));
}
static void show_answers(void) {
    printf("answers of $A01FF6: %lu, %lu of them not the reference's\n", s_answers, s_wrong_answers);
}

void sor1_sound_driver(uint32_t entry) {
    if (entry != DRIVER) {
        sor1_outside_slice(entry);
        return;
    }
    if (s_calls++ == 0u) {
        const char *const mode = getenv("SOUND_MODE"), *const log = getenv("SOUND_LOG");
        s_stub_mode = mode != NULL && strcmp(mode, "synth") == 0 ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED;
        s_log = log != NULL ? fopen(log, "w") : NULL;
        (void)atexit(show_answers);
        (void)atexit(show_count);
    }
    layer_sound_driver(entry);
    sor1_sat_sound_work();
    sor1_sat_sound_frame();
    /* The stream is the song whose voices the driver plays, and none after a stop. */
    if (sor1_r32(0xFFF014u) != song_voices(s_song)) sound_bad("the stream's song, voices at", sor1_r32(0xFFF014u), s_song, 0u);
    if (s_stub_mode == SAT_AUDIO_STREAMED && s_stub_on) {
        const unsigned fade = sor1_r8(0xFFF002u); /* 16 steps of 0.75 dB, two of the SCSP's */
        if (s_stub_level != (fade != 0u ? 2u * (16u - fade) : 0u)) sound_bad("the stream's level, at fade step", fade, s_stub_level, 0u);
        if (s_stub_paused != (sor1_r8(0xFFF007u) != 0u)) sound_bad("the stream's pause, at $FFF007", sor1_r8(0xFFF007u), s_stub_paused, 0u);
    }
    if (read_waits()) sound_bad("a read not made, of", 0xA01FF6u, 0u, 0u);
    if (s_write_head != s_write_tail && s_writes[s_write_head % WRITE_QUEUE].call == s_calls) {
        sound_bad("a write not made, to", s_writes[s_write_head % WRITE_QUEUE].addr, 0u, 0u);
    }
}
