/* sor1_sat_sound.c (M3.3-audio) with a stub driver and a stub sat_audio. What the driver itself
 * writes is tests/parity/sor1_sound_run.sh's; here: which of its writes reach the SCSP in each mode,
 * the samples, the song, the fade, the pause, and the change of mode. */
#include <assert.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>
#define cpu_frt_count_get only_through_sat_hw_frt /* interrupts masked */
#include "../../src/sor1/saturn/sor1_sat_sound.c"

/* --- the driver: one frame is what s_play does --- */
static const sor1_snd_io_t *g_io;
static void (*g_play)(void);
void sor1_snd_set_io(const sor1_snd_io_t *io) { g_io = io; }
void sor1_snd_frame(void) {
    if (g_play != NULL) g_play();
    for (uint32_t i = 0; i < 3u; i++) sor1_w8(QUEUE + i, 0u);
}

uint16_t sat_hw_frt(void) { return 0u; }

/* --- sat_audio --- */
static sat_audio_mode_t g_mode;
static bool g_on, g_paused, g_starting, g_bad_bank, g_cut;
static unsigned g_level, g_voice, g_sample, g_voices;
static uint8_t g_song;
static struct { uint8_t part, reg, value; } g_ym[1024];
static uint32_t g_yms, g_psgs;
static uint8_t g_psg[64];
static sat_audio_status_t g_status;

sat_audio_mode_t sat_audio_mode(void) { return g_mode; }
bool sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *r) {
    g_mode = mode;
    g_status = (sat_audio_status_t){ 0 };
    g_on = g_starting = false;
    g_song = 0u;
    *r = (sat_audio_mode_report_t){ .tries = 1u, .bank_crc = g_bad_bank ? 2u : 1u, .pak_crc = 1u, .bank_bytes = 1u };
    return true;
}
bool sat_audio_bgm_start(const char *path) {
    assert(memcmp(path, "AUDIO/S1_", 9u) == 0);
    g_song = (uint8_t)((path[9] - '0') << 4 | (path[10] <= '9' ? path[10] - '0' : path[10] - 'A' + 10));
    assert(g_song >= 0x81u);
    g_on = g_paused = false;
    g_level = 0u;
    g_status.cd_errors = 0u; /* the starves stay until the sound CPU plays (MB_STARVES) */
    return g_starting = g_song != 0x91u; /* one song is not on the disc */
}
static unsigned g_stops;
void sat_audio_bgm_stop(void) { g_stops++; g_on = g_starting = g_paused = false; g_song = 0u; }
static unsigned g_levels, g_updates;
void sat_audio_bgm_level(unsigned tl) { g_levels++; if (g_on) g_level = tl; } /* and playing begins at full level */
void sat_audio_bgm_pause(bool paused) { if (g_on) g_paused = paused; } /* as sat_audio.c: nothing before the stream is on */
void sat_audio_update(void) { g_updates++; }
void sat_audio_status(sat_audio_status_t *out) { *out = g_status; }
sat_audio_bgm_state_t sat_audio_bgm_state(void) {
    return g_on ? SAT_BGM_PLAYING : g_starting ? SAT_BGM_STARTING : SAT_BGM_OFF;
}
void sat_audio_fx_reg(uint8_t part, uint8_t reg, uint8_t value) {
    assert(part < 2u);
    g_ym[g_yms].part = part;
    g_ym[g_yms].reg = reg;
    g_ym[g_yms++].value = value;
}
void sat_audio_fx_psg(uint8_t value) { g_psg[g_psgs++] = value; }
static unsigned g_flushes, g_sent, g_sent_cut; /* what the last flush had to send */
void sat_audio_fx_flush(void) {
    g_flushes++;
    g_sent = g_yms + g_psgs;
    g_sent_cut = g_cut;
}
bool sat_audio_fx_sample(unsigned id) { g_sample = id; g_cut = false; return true; }
void sat_audio_fx_sample_stop(void) { g_cut = g_mode == SAT_AUDIO_SYNTHESIZED; }
bool sat_audio_voice_play(unsigned id) { g_voice = id; g_voices++; return true; }

/* --- the checks --- */
static void frame(void (*play)(void)) {
    g_play = play;
    g_yms = g_psgs = 0u;
    g_voice = g_sample = 99u;
    sor1_sound_driver(0x072914u);
    g_flushes = g_updates = 0u;
    sor1_sat_sound_work();
    assert(g_updates == 1u && g_flushes == 0u && g_voice == 99u); /* nothing sounds before the VBlank */
    sor1_sat_sound_frame();
    assert(g_flushes == 1u && sor1_sat_sound_stats()->samples == g_voices);
    g_play = NULL;
}
static void ask(uint8_t a, uint8_t b) {
    sor1_w8(QUEUE, a);
    sor1_w8(QUEUE + 1u, b);
}
static void song(void) { /* a stop, then the voices */
    g_io->ym(NULL, 0u, 0x2Bu, 0x80u);
    sor1_w8(FADE, 0u);
    sor1_w8(PAUSED, 0u);
    sor1_w32(MUSIC_VOICES, 0x74000u);
    sor1_w8(0xFFF1C0u, 0x80u); /* the last of its tracks */
}
static void stop(void) {
    song();
    sor1_w32(MUSIC_VOICES, 0u);
}
static void start(uint8_t s) {
    ask(s, 0u);
    frame(song);
    g_on = g_starting;
    g_starting = false;
}

static void songs(void) {
    ask(0x81u, 0x8Eu); /* the last song asked for wins, whatever else is in the queue */
    sor1_w8(QUEUE + 2u, 0xA3u);
    sor1_w8(QUEUE + 3u, 0x85u); /* not of the queue */
    frame(song);
    assert(g_song == 0x8Eu && sor1_sat_sound_stats()->music == 0u);
    sor1_w8(PAUSED, 1u);
    frame(NULL); /* the stream is not on yet */
    assert(!g_paused);
    g_on = true;
    g_starting = false;
    frame(NULL);
    assert(g_paused && sor1_sat_sound_stats()->music == 1u);
    sor1_w8(PAUSED, 0x80u); /* the pause's last frame: the driver does nothing in it */
    frame(NULL);
    assert(g_paused);
    sor1_w8(PAUSED, 0u);
    frame(NULL);
    assert(!g_paused);

    sor1_w8(FADE, 16u);
    frame(NULL);
    assert(g_level == 0u && g_levels == 0u && sor1_sat_sound_stats()->music == 1u);
    sor1_w8(FADE, 15u);
    frame(NULL);
    assert(g_level == 2u); /* 0.75 dB */
    sor1_w8(FADE, 1u);
    frame(NULL);
    assert(g_level == 30u);
    start(0x82u);
    assert(g_song == 0x82u && g_level == 0u);
    sor1_w8(FADE, 15u);
    frame(NULL);
    assert(g_level == 2u); /* though the last fade began the same */

    ask(0x82u, 0u); /* a fade that begins before the stream plays */
    frame(song);
    sor1_w8(FADE, 14u);
    frame(NULL);
    g_on = true;
    g_starting = false;
    frame(NULL);
    assert(g_level == 4u);

    sor1_w8(FADE, 0u);
    g_levels = 0u;
    frame(NULL);
    frame(NULL);
    assert(g_level == 0u && g_levels == 1u);
    frame(stop);
    assert(g_song == 0u && sor1_sat_sound_stats()->music_missing == 0u);
    g_stops = 0u;
    frame(NULL);
    assert(g_stops == 0u); /* once */
    start(0x91u);
    start(0x91u);
    assert(g_song == 0u && sor1_sat_sound_stats()->music_missing == 2u);
    ask(0x84u, 0u);
    frame(song);
    g_starting = false; /* and it does not start */
    frame(NULL);
    assert(g_song == 0u && sor1_sat_sound_stats()->music_missing == 3u);
    ask(0x84u, 0xE0u);
    frame(stop); /* the stop was the last word */
    assert(g_song == 0u);
    start(0x83u);
    sor1_w32(MUSIC_VOICES, 0u); /* the game clears the driver's memory */
    frame(NULL);
    assert(g_song == 0u);

    start(0x84u);
    g_status.starves = 2u;
    frame(NULL);
    g_status.starves = 3u;
    g_status.cd_errors = 1u;
    start(0x85u);            /* counted in the frame that starts the next song */
    frame(NULL);             /* the last song's count still stands */
    g_status.cd_errors = 1u; /* the next song's first */
    g_status.starves = 1u;
    frame(NULL);
    frame(NULL);
    assert(sor1_sat_sound_stats()->starves == 4u && sor1_sat_sound_stats()->cd_errors == 2u);
}

static void every_write(void) {
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned reg = 0x30u; reg < 0xB7u; reg++) g_io->ym(NULL, (uint8_t)part, (uint8_t)reg, 0x11u);
    }
    for (unsigned c = 0; c < 7u; c++) g_io->ym(NULL, 0u, 0x28u, (uint8_t)(0xF0u | c));
    g_io->psg(NULL, 0x9Fu);
}
static void cuts(void) {
    g_io->ym(NULL, 0u, 0x42u, 0x7Fu);
    g_io->ym(NULL, 1u, 0x8Cu, 0x0Fu);
    g_io->ym(NULL, 0u, 0x28u, 0x02u);
    g_io->ym(NULL, 0u, 0x27u, 0x40u);
    g_io->ym(NULL, 0u, 0x42u, 0x7Eu); /* not one */
}
static void writes(void) {
    frame(every_write);
    assert(g_yms == 0u && g_psgs == 0u); /* the stream has them */
    frame(cuts);
    assert(g_yms == 4u && g_ym[0].reg == 0x42u && g_ym[0].value == 0x7Fu);
    sor1_w8(MUSIC_FM3, 0x81u);
    frame(every_write);
    assert(g_yms == 0x22u + 6u + 1u && g_psgs == 0u); /* $32, $36 .. $B6, the rest of $A8-$AE, and the key on */
    for (uint32_t i = 0; i < g_yms; i++) {
        const uint8_t reg = g_ym[i].reg;
        assert(g_ym[i].part == 0u && (reg == 0x28u ? g_ym[i].value == 0xF2u : (reg & 3u) == 2u || (reg >= 0xA8u && reg < 0xB0u)));
    }
    sor1_w8(MUSIC_FM3, 0x80u);
    sor1_w8(MUSIC_FM4, 0x81u);
    frame(every_write);
    assert(g_yms == 0x22u + 1u); /* $30, $34 .. $B4 of part 2, and the key on */
    for (uint32_t i = 0; i < g_yms; i++) {
        assert(g_ym[i].reg == 0x28u ? g_ym[i].value == 0xF4u : g_ym[i].part == 1u && (g_ym[i].reg & 3u) == 0u);
    }
    sor1_w8(MUSIC_FM3, 0u);
    sor1_w8(MUSIC_FM4, 0u);
}

static uint8_t g_ask;
static void sample(void) { g_io->z80_w8(NULL, 0x1FFFu, g_ask); }
static void cut_sample(void) {
    g_io->z80_w8(NULL, 0x1FFFu, 0x86u);
    g_io->z80_w8(NULL, 0x1FFFu, 0x85u);
}
static void cut_then_sample(void) {
    g_io->z80_w8(NULL, 0x1FFFu, 0x85u);
    g_io->z80_w8(NULL, 0x1FFFu, 0x86u);
}
static uint8_t g_plays;
static void elsewhere(void) { g_io->z80_w8(NULL, 0x1FFEu, 0x86u); }
static void cut_and_read(void) {
    g_io->z80_w8(NULL, 0x1FFFu, 0x85u);
    g_plays = g_io->z80_r8(NULL, 0x1FF6u);
}
static void read_flag(void) { g_plays = g_io->z80_r8(NULL, 0x1FF6u); }
static void read_other(void) { g_plays = g_io->z80_r8(NULL, 0x1FF7u); }
static void samples(void) {
    static const struct { uint8_t ask, entry; } k[] = { { 0x81u, 0u }, { 0x84u, 3u }, { 0x86u, 4u }, { 0x91u, 15u } };
    for (unsigned synth_too = 0; synth_too < 2u; synth_too++) {
        g_mode = synth_too != 0u ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED;
        for (unsigned i = 0; i < sizeof k / sizeof k[0]; i++) {
            g_ask = k[i].ask;
            frame(sample);
            /* the drums of the music are in the stream */
            assert(g_voice == (synth_too == 0u && k[i].ask >= 0x86u ? k[i].entry : 99u));
            assert(g_sample == (synth_too != 0u ? k[i].entry : 99u));
        }
        /* Frames in which the Z80 says so, from the request on. */
        static const uint8_t k_long[] = { 29, 26, 15, 17, 27, 29, 14, 10, 17, 13, 20, 24 };
        for (unsigned i = 0; i < sizeof k_long; i++) {
            g_ask = (uint8_t)(0x86u + i);
            frame(sample);
            for (unsigned n = 1; n < 32u; n++) {
                frame(read_flag);
                assert(g_plays == (n < k_long[i]));
            }
        }
        frame(elsewhere);
        assert(g_voice == 99u && g_sample == 99u);
        g_ask = 0x86u;
        frame(sample);
        frame(cut_and_read);
        assert(g_plays == 0u);
        frame(sample);
        g_plays = 9u;
        frame(read_other);
        assert(g_plays == 0u);
        frame(sample);
        g_ask = 0x83u; /* a drum ends the effect's */
        frame(sample);
        frame(read_flag);
        assert(g_plays == 0u);
        g_ask = 0x86u;
        frame(sample);
        g_ask = 0x85u; /* the empty sample */
        g_cut = false;
        frame(sample);
        assert(g_voice == 99u && g_sample == 99u && g_cut == (synth_too != 0u));
        frame(read_flag);
        assert(g_plays == 0u);
        if (synth_too == 0u) {
            frame(cut_sample);
            assert(g_voice == 99u);
        }
        g_cut = false;
        frame(cut_then_sample);
        assert(!g_cut);
    }
    g_mode = SAT_AUDIO_STREAMED;
}

/* The chip in some state: every register the driver writes, each with a value of its own. */
static uint8_t value_of(unsigned part, unsigned reg) { return (uint8_t)(reg * 2u + part + 1u); }
static bool exists(unsigned part, unsigned reg) {
    if (part == 0u && (reg == 0x22u || reg == 0x27u || reg == 0x2Bu)) return true;
    return reg >= 0x30u && reg < 0xB7u && (reg & 3u) != 3u && (part == 0u || reg < 0xA8u || reg >= 0xB0u);
}
static void all_registers(void) {
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned reg = 0; reg < 0x100u; reg++) {
            if (exists(part, reg)) g_io->ym(NULL, (uint8_t)part, (uint8_t)reg, value_of(part, reg));
        }
    }
    for (unsigned c = 0; c < 7u; c++) {
        if (c != 3u) g_io->ym(NULL, 0u, 0x28u, (uint8_t)((c * 0x20u + 0x10u) | c));
    }
    s_stopped = false;
}
static void chip_is_whole(void) {
    static uint32_t at[2][0x100];
    memset(at, 0, sizeof at);
    uint32_t n = 0u, key = 0u;
    for (uint32_t i = 0; i < g_yms; i++) {
        const unsigned part = g_ym[i].part, reg = g_ym[i].reg, value = g_ym[i].value;
        if (part == 0u && reg == 0x28u) {
            const unsigned c = value & 7u;
            assert(value == ((c * 0x20u + 0x10u) | c) && c != 3u && (key >> c & 1u) == 0u);
            key |= 1u << c;
            continue;
        }
        assert(key == 0u && exists(part, reg) && value == value_of(part, reg) && at[part][reg] == 0u); /* the keys come last */
        at[part][reg] = i + 1u;
        n++;
        /* A pitch's high part waits for its low part. */
        if (reg >= 0xA0u && reg < 0xB0u && (reg & 4u) == 0u) assert(at[part][reg + 4u] == i);
    }
    uint32_t all = 0u;
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned reg = 0; reg < 0x100u; reg++) all += exists(part, reg);
    }
    assert(n == all && key == 0x77u);
}

static void note(void) {
    g_io->ym(NULL, 1u, 0xA5u, 0x22u);
    g_io->ym(NULL, 1u, 0xA1u, 0x69u);
    g_io->ym(NULL, 0u, 0x28u, 0xF5u);
    g_io->psg(NULL, 0x8Eu);
    g_io->psg(NULL, 0x0Fu);
    g_io->psg(NULL, 0x95u);
    g_io->psg(NULL, 0xA3u);
    g_io->psg(NULL, 0x01u);
    g_io->psg(NULL, 0xC3u);
    g_io->psg(NULL, 0x21u);
    g_io->psg(NULL, 0xC4u); /* the low bits again */
    g_io->psg(NULL, 0xE7u);
    g_io->psg(NULL, 0xFFu);
}
/* The driver stops the game: the halt screen's commits run the hook again. */
static unsigned g_depth;
static void halt(void) {
    assert(++g_depth == 1u);
    sor1_sat_sound_work();
}
static void halts(void) {
    g_play = halt;
    sor1_sound_driver(0x072914u);
    sor1_sat_sound_work();
    g_play = NULL;
}

static void change(void) {
    start(0x81u);
    assert(g_song == 0x81u);
    ym(NULL, 0u, 0x28u, 0x02u);
    ym(NULL, 0u, 0x32u, 0x72u); /* only $28 is a key */
    assert(s_chip.key[2] == 0x02u);
    frame(all_registers);
    sor1_sat_sound_switch();
    frame(NULL);
    chip_is_whole();
    sor1_sat_sound_switch();
    frame(NULL);
    memset(&g_sor1_sound_stats, 0, sizeof g_sor1_sound_stats);
    g_voices = 0u;
    start(0x81u);
    frame(note);
    assert(g_yms == 0u);
    g_status.cd_errors = g_status.starves = 1u;
    frame(NULL);
    sor1_sat_sound_switch();
    frame(NULL);
    frame(NULL); /* the counts began again with the mode */
    assert(sor1_sat_sound_stats()->starves == 1u && sor1_sat_sound_stats()->cd_errors == 1u);
    sor1_sat_sound_switch();
    frame(NULL);
    g_sor1_sound_stats.switches = 0u;
    sor1_sat_sound_switch();
    frame(NULL);
    assert(g_mode == SAT_AUDIO_SYNTHESIZED && sor1_sat_sound_stats()->switches == 1u);
    uint32_t hi = 0u, lo = 0u, key = 0u;
    for (uint32_t i = 0; i < g_yms; i++) {
        if (g_ym[i].part == 1u && g_ym[i].reg == 0xA5u && g_ym[i].value == 0x22u) hi = i;
        if (g_ym[i].part == 1u && g_ym[i].reg == 0xA1u && g_ym[i].value == 0x69u) lo = i;
        if (g_ym[i].reg == 0x28u && g_ym[i].value == 0xF5u) key = i;
        assert(g_ym[i].reg != 0x28u || (g_ym[i].value & 7u) != 3u); /* there is no such channel */
    }
    assert(hi != 0u && hi < lo && lo < key); /* the note that sounds goes on */
    static const uint8_t k_psg[] = { 0x8Eu, 0x0Fu, 0x95u, 0xA3u, 0x01u, 0xC4u, 0x21u, 0xE7u, 0xFFu };
    assert(g_psgs == sizeof k_psg && memcmp(g_psg, k_psg, sizeof k_psg) == 0);
    start(0x82u);
    assert(g_song == 0u); /* no stream in this mode, but it is the song to come back to */
    sor1_sat_sound_switch();
    frame(NULL);
    assert(g_mode == SAT_AUDIO_STREAMED && g_song == 0x82u && sor1_sat_sound_stats()->switch_failures == 0u);
    g_on = true;
    g_starting = false;
    sor1_w8(FADE, 11u);
    frame(NULL);
    assert(g_level == 10u);
    sor1_sat_sound_switch();
    frame(NULL);
    g_bad_bank = true;
    sor1_sat_sound_switch();
    frame(NULL);
    g_level = 0u;
    g_on = true;
    g_starting = false;
    frame(NULL);
    assert(g_level == 10u); /* the new stream is in the fade too */
    sor1_w8(FADE, 0u);
    assert(sor1_sat_sound_stats()->switches == 4u && sor1_sat_sound_stats()->switch_failures == 1u);
    assert(sor1_sat_sound_stats()->switch_bank_crc == 2u && sor1_sat_sound_stats()->switch_pak_crc == 1u);
    g_bad_bank = false;

    ask(0x83u, 0u);
    frame(song); /* and the mode changes before the stream is on */
    sor1_sat_sound_switch();
    frame(NULL);
    /* A song that plays once has ended: only an effect's track runs. */
    for (uint32_t at = MUSIC_TRACKS; at < MUSIC_END; at += TRACK) sor1_w8(at, 0u);
    sor1_w8(0xFFF1F0u, 0x80u);
    sor1_sat_sound_switch();
    frame(NULL);
    frame(NULL);
    assert(g_mode == SAT_AUDIO_STREAMED && g_song == 0u && sor1_sat_sound_stats()->music_missing == 0u);
    assert(sor1_sat_sound_stats()->switch_failures == 1u);
}

/* The game ends with notes held: each operator and PSG voice silent, each key off, all sent at once. */
static void ends(sat_audio_mode_t mode) {
    g_mode = mode;
    g_on = true;
    g_cut = false;
    g_yms = g_psgs = 0u;
    g_flushes = 0u;
    s_voice = 3;
    sor1_sound_driver(0x072914u);
    sor1_sat_sound_end();
    assert(g_sent == g_yms + g_psgs && g_sent_cut == g_cut && s_calls == 0u);
    uint32_t level = 0u, off = 0u;
    for (uint32_t i = 0; i < g_yms; i++) {
        if (g_ym[i].reg == 0x28u) {
            assert(g_ym[i].part == 0u && g_ym[i].value < 7u && (g_ym[i].value & 3u) != 3u);
            off |= 1u << g_ym[i].value;
        } else {
            assert((g_ym[i].reg & 0xF0u) == 0x40u && g_ym[i].value == 0x7Fu && off == 0u);
            level |= 1u << ((g_ym[i].reg & 0xFu) + 16u * g_ym[i].part);
        }
    }
    assert(level == 0x77777777u && off == 0x77u && !g_on && s_voice == -1 && g_flushes == 1u);
    const bool synthesized = mode == SAT_AUDIO_SYNTHESIZED;
    assert(g_cut == synthesized && g_psgs == (synthesized ? 4u : 0u));
    assert(g_psgs == 0u || memcmp(g_psg, "\x9F\xBF\xDF\xFF", 4u) == 0);
}

int main(void) {
    songs();
    writes();
    samples();
    change();
    halts();
    ends(SAT_AUDIO_SYNTHESIZED);
    ends(SAT_AUDIO_STREAMED);
    puts("sor1_sat_sound: ok");
    return 0;
}
