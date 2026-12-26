/*
 * SoR1's sound on the Saturn (M3.3-audio): the native driver (src/sor1/sound) with its
 * device writes turned into the SCSP's by sat_audio.
 *
 * The VBlank handler ends with the driver ($019D16). Its frame runs in sor1_sat_sound_work,
 * while the picture's sprites plot and before the VBlank that shows them: the game sees the
 * same work RAM, no picture waits for it, and it may end after that VBlank. What it wrote
 * reaches the SCSP in sor1_sat_sound_frame, always at the VBlank, so the tempo is even. The
 * whole driver runs in both modes, so its memory is the cartridge's in both.
 *
 *   Synthesized  every write goes to ym_scsp; the Z80's samples play on the PCM slot
 *   Streamed     the music is AUDIO/S1_xx.ADP, so its own writes go nowhere: the effects take
 *                FM channel 3 or 4 from it (the track's flag $01), and only a taken channel's
 *                writes pass, with the key offs and cuts, which a stop makes. The music's
 *                drums ($81-$85) are in the stream; an effect's sample plays on the voice slot.
 *                The fade and the pause are read from the driver's memory
 *
 * CD work stays out of the logic fiber.
 */
#include <yaul.h>

#include "sor1_sat.h"

#include "sat_audio.h"
#include "sat_hw.h"
#include "sor1_game.h"
#include "sor1_snd.h"

enum {
    FADE = 0xFFF002, PAUSED = 0xFFF007, QUEUE = 0xFFF00A,
    MUSIC_VOICES = 0xFFF014, /* 0 when no song was started since the last stop */
    MUSIC_FM3 = 0xFFF0A0, MUSIC_FM4 = 0xFFF0D0, TAKEN = 0x01,
    MUSIC_TRACKS = 0xFFF040, MUSIC_END = 0xFFF1F0, TRACK = 0x30, ON = 0x80,
    FADE_STEPS = 16, STEP_TL = 2, /* the driver's step, 0.75 dB, in the SCSP's 0.375 dB */
    SAMPLE = 0x1FFF, SAMPLE_PLAYS = 0x1FF6, FIRST_EFFECT = 0x86, NO_SAMPLE = 0x85,
};

/* The YM2612 and the PSG as the driver left them, for a change of mode. */
static struct {
    uint8_t reg[2][256], key[8], psg[8][2], latch;
} s_chip;
static uint32_t s_calls;   /* of the driver, asked for by the handler */
static bool s_stopped;     /* the driver's frame stopped everything */
static uint8_t s_song;     /* the last one started, 0 after a stop */
static uint8_t s_left;     /* frames that $A01FF6 still says an effect's sample plays */
static uint8_t s_level;    /* of the stream's fade */
static bool s_starting;
static int s_switch = -1;
static int s_voice = -1;   /* the sample to play on the voice slot */
sor1_sat_sound_stats_t g_sor1_sound_stats; /* sor1_slice_check.sh reads it */

static bool synth(void) { return sat_audio_mode() == SAT_AUDIO_SYNTHESIZED; }

/* --- the driver's writes --- */

/* Whether the write is an effect's, in Streamed mode. */
static bool effects_write(unsigned part, uint8_t reg, uint8_t value) {
    if (part == 0u && reg < 0x30u) {
        if (reg != 0x28u || (value & 0xF0u) == 0u) return true;
        part = value >> 2 & 1u;
        reg = value & 3u;
    }
    if ((reg & 0xF0u) == 0x40u && value == 0x7Fu) return true; /* a cut */
    if ((reg & 0xF0u) == 0x80u && value == 0x0Fu) return true;
    if (part == 0u && ((reg & 3u) == 2u || (reg >= 0xA8u && reg < 0xB0u))) return (sor1_r8(MUSIC_FM3) & TAKEN) != 0u;
    return part == 1u && (reg & 3u) == 0u && (sor1_r8(MUSIC_FM4) & TAKEN) != 0u;
}

static void ym_pass(unsigned part, uint8_t reg, uint8_t value) {
    if (!synth() && !effects_write(part, reg, value)) return;
    sat_audio_fx_reg((uint8_t)part, reg, value);
}

static void ym(void *ctx, uint8_t part, uint8_t reg, uint8_t value) {
    (void)ctx;
    s_chip.reg[part][reg] = value;
    if (part == 0u && reg == 0x28u) s_chip.key[value & 7u] = value;
    if (part == 0u && reg == 0x2Bu) s_stopped = true; /* only a stop writes it */
    ym_pass(part, reg, value);
}

static void psg(void *ctx, uint8_t value) {
    (void)ctx;
    if ((value & 0x80u) != 0u) s_chip.latch = value >> 4 & 7u;
    s_chip.psg[s_chip.latch][(value & 0x80u) == 0u] = value;
    if (synth()) sat_audio_fx_psg(value); /* no effect uses it */
}

/* A sample's number: SFX.PAK has $81-$84, then $86-$91. */
static void z80_w8(void *ctx, uint16_t addr, uint8_t value) {
    /* Frames from the request on in which $A01FF6 is not 0, by the Z80's own time. */
    static const uint8_t k_frames[] = { 29, 26, 15, 17, 27, 29, 14, 10, 17, 13, 20, 24 };
    (void)ctx;
    if (addr != SAMPLE) return;
    const bool effect = value >= FIRST_EFFECT;
    s_left = effect ? k_frames[(value - FIRST_EFFECT) % sizeof k_frames] : 0u;
    if (value == NO_SAMPLE) {
        s_voice = -1;
        sat_audio_fx_sample_stop(); /* Synthesized's own */
        return;
    }
    const unsigned entry = value - (effect ? 0x82u : 0x81u);
    if (synth()) (void)sat_audio_fx_sample(entry);
    else if (effect) s_voice = (int)entry;
}

static uint8_t z80_r8(void *ctx, uint16_t addr) {
    (void)ctx;
    return addr == SAMPLE_PLAYS && s_left != 0u ? 1u : 0u;
}

void sor1_sat_sound_tick(void) {
    static const sor1_snd_io_t k_io = { ym, psg, z80_w8, z80_r8, 0 };
    sor1_snd_set_io(&k_io);
    if (s_left != 0u) s_left--;
    sor1_snd_frame();
}

void sor1_sound_driver(uint32_t entry) {
    (void)entry;
    s_calls++;
}

/* --- the frame --- */

const char *sor1_sat_song_path(uint8_t song) {
    static const char k_hex[] = "0123456789ABCDEF";
    static char s_path[] = "AUDIO/S1_xx.ADP";
    s_path[9] = k_hex[song >> 4];
    s_path[10] = k_hex[song & 0xFu];
    return s_path;
}

/* sat_audio's counters begin again with a song and with a mode, so each frame's rise is added
 * up, before this frame can do either; `count` false takes them as they stand after it. The
 * sound CPU clears its own (starves) only when the stream plays, so a fall is a new count. In
 * Synthesized mode a starve is a write that the register queue had no room for. */
static void note_errors(bool count) {
    static uint32_t starves, cd_errors;
    sat_audio_status_t now;
    sat_audio_status(&now);
    if (count) {
        g_sor1_sound_stats.starves += now.starves >= starves ? now.starves - starves : now.starves;
        g_sor1_sound_stats.cd_errors += now.cd_errors - cd_errors;
    }
    starves = now.starves;
    cd_errors = now.cd_errors;
}

static void stream_start(void) {
    s_level = 0u;
    s_starting = s_song != 0u && sat_audio_bgm_start(sor1_sat_song_path(s_song));
    note_errors(false);
    if (s_starting) return;
    sat_audio_bgm_stop();
    g_sor1_sound_stats.music_missing += s_song != 0u;
}

/* One frame of the driver; a song, a stop. */
static void driver_frame(void) {
    uint8_t song = 0u;
    for (uint32_t i = 0; i < 3u; i++) { /* of the queue the last song wins: they alone have the top priority */
        const uint8_t r = sor1_r8(QUEUE + i);
        if (r >= SOR1_FIRST_SONG && r <= SOR1_LAST_SONG) song = r;
    }
    s_stopped = false;
    sor1_sat_sound_tick();
    const bool playing = sor1_r32(MUSIC_VOICES) != 0u;
    if (!s_stopped && (playing || s_song == 0u)) return; /* the game clears the driver's memory itself at a stage's start */
    s_song = playing ? song : 0u;
    if (!synth()) stream_start();
}

/* The chip's state again, into a mode that has just begun. */
static void chip_again(void) {
    static const uint8_t k_order[] = { 0xA4, 0xA0, 0xA5, 0xA1, 0xA6, 0xA2 };
    static const uint8_t k_order3[] = { 0xAC, 0xA8, 0xAD, 0xA9, 0xAE, 0xAA };
    static const uint8_t k_global[] = { 0x22, 0x27, 0x2B };
    for (unsigned i = 0; i < sizeof k_global; i++) ym_pass(0u, k_global[i], s_chip.reg[0][k_global[i]]);
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned reg = 0x30u; reg < 0xB7u; reg++) {
            if ((reg & 3u) != 3u && (reg < 0xA0u || reg >= 0xB0u)) ym_pass(part, (uint8_t)reg, s_chip.reg[part][reg]);
        }
        for (unsigned i = 0; i < sizeof k_order; i++) ym_pass(part, k_order[i], s_chip.reg[part][k_order[i]]);
    }
    for (unsigned i = 0; i < sizeof k_order3; i++) ym_pass(0u, k_order3[i], s_chip.reg[0][k_order3[i]]);
    for (unsigned c = 0; c < 7u; c++) {
        if (c != 3u) ym_pass(0u, 0x28u, (uint8_t)((s_chip.key[c] & 0xF0u) | c));
    }
    for (unsigned l = 0; synth() && l < 8u; l++) {
        if (s_chip.psg[l][0] == 0u) continue;
        sat_audio_fx_psg(s_chip.psg[l][0]);
        if (s_chip.psg[l][1] != 0u) sat_audio_fx_psg(s_chip.psg[l][1]); /* a pitch's high bits */
    }
}

static bool song_goes_on(void) {
    for (uint32_t at = MUSIC_TRACKS; at < MUSIC_END; at += TRACK) {
        if ((sor1_r8(at) & ON) != 0u) return true;
    }
    return false;
}

/* The full reset into the other mode (master plan §3.2). The driver's memory is not touched:
 * Synthesized goes on where the driver is, Streamed starts the song again, but not one that has ended. */
static void do_switch(sat_audio_mode_t mode) {
    sat_audio_mode_report_t rep;
    const bool ok = sat_audio_set_mode(mode, &rep);
    g_sor1_sound_stats.switches++;
    g_sor1_sound_stats.switch_bank_crc = rep.bank_crc;
    g_sor1_sound_stats.switch_pak_crc = rep.pak_crc;
    g_sor1_sound_stats.switch_failures += !ok || (mode == SAT_AUDIO_STREAMED && rep.bank_crc != rep.pak_crc);
    s_starting = false;
    note_errors(false);
    chip_again();
    if (mode == SAT_AUDIO_STREAMED && song_goes_on()) stream_start();
}

void sor1_sat_sound_switch(void) {
    s_switch = synth() ? (int)SAT_AUDIO_STREAMED : (int)SAT_AUDIO_SYNTHESIZED;
}

/* The stream's own part of the frame. */
static void stream_frame(void) {
    if (s_starting) {
        const sat_audio_bgm_state_t state = sat_audio_bgm_state();
        if (state == SAT_BGM_STARTING) return; /* no level and no pause reaches it yet */
        s_starting = false;
        if (state == SAT_BGM_PLAYING) {
            g_sor1_sound_stats.music++;
        } else {
            sat_audio_bgm_stop();
            g_sor1_sound_stats.music_missing++;
        }
    }
    const uint8_t fade = sor1_r8(FADE);
    const uint8_t level = fade != 0u ? (uint8_t)(STEP_TL * (FADE_STEPS - fade)) : 0u;
    if (level != s_level) {
        s_level = level;
        sat_audio_bgm_level(level);
    }
    sat_audio_bgm_pause(sor1_r8(PAUSED) != 0u);
}

void sor1_sat_sound_work(void) {
    const uint16_t t0 = sat_hw_frt();
    note_errors(true);
    while (s_calls != 0u) {
        s_calls--; /* first: a driver that stops the game shows the halt screen through this same hook */
        driver_frame();
    }
    sat_audio_update();
    if (!synth()) stream_frame();
    g_sor1_sound_stats.work_ticks = (uint16_t)(sat_hw_frt() - t0);
}

void sor1_sat_sound_frame(void) {
    if (s_switch >= 0) {
        do_switch((sat_audio_mode_t)s_switch);
        s_switch = -1;
    }
    sat_audio_fx_flush();
    if (s_voice >= 0) g_sor1_sound_stats.samples += sat_audio_voice_play((unsigned)s_voice);
    s_voice = -1;
}

void sor1_sat_sound_end(void) {
    s_calls = 0u; /* no song starts on the halt screen */
    sat_audio_bgm_stop();
    for (unsigned part = 0; part < 2u; part++) {
        for (unsigned reg = 0x40u; reg < 0x50u; reg++) {
            if ((reg & 3u) != 3u) sat_audio_fx_reg((uint8_t)part, (uint8_t)reg, 0x7Fu);
        }
    }
    for (unsigned c = 0; c < 7u; c++) {
        if (c != 3u) sat_audio_fx_reg(0u, 0x28u, (uint8_t)c);
    }
    for (unsigned v = 0; synth() && v < 4u; v++) sat_audio_fx_psg((uint8_t)(0x9Fu | v << 5));
    sat_audio_fx_sample_stop();
    sat_audio_fx_flush();
    s_voice = -1;
}

const sor1_sat_sound_stats_t *sor1_sat_sound_stats(void) { return &g_sor1_sound_stats; }
