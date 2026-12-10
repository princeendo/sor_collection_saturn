/*
 * SoR2's sound boundary on the Saturn (M2.2b slice; master plan §4.1).
 * Streamed mode: the music is a stream; the sound driver's effect channels
 * run natively (src/sor2/sound, M2.3-audio step 3), as below.
 * Synthesized mode (M2.3-audio step 4): every request and both frame
 * entries go to the native driver, whose YM2612 and PSG writes go through
 * ym_scsp's sequencer (sat_audio_fx_*); its Z80 sample requests ($1FFF:
 * $81-$85 are SFX.PAK entries 0-4, $8A + n entry 5 + n) play SFX.PAK's
 * decoded samples on the PCM slot, and the Z80's "playing" flag ($1FF6)
 * reads 1 while that sample lasts.
 *
 *   sor2_sound_request(r)   ($040008) recorded; the scheduler acts on it
 *                           after the logic's frame (sor2_sat_sound_frame),
 *                           outside the logic fiber, so CD access never runs
 *                           on the fiber's 4 KiB stack:
 *     $0100-$01FF           music: AUDIO/S2_xx.ADP (xx the low byte, as
 *                           tools/pack/bgm_tables.json names them) starts as
 *                           an ADPCM stream; the frame's last music request
 *                           wins. A request with no stream on the disc is
 *                           counted (music_missing) and the music stops.
 *                           $0100 is Stage 1's music (S2_00), which the stage
 *                           start requests before its title card: injected
 *                           into a paused Stage 1 on the reference it plays
 *                           an 89.7 s loop (M2.2b), so it is not a stop.
 *     $0000, $0002          the stream pauses where it is (the effects go
 *                           on) and resumes from there (INV-003); a $01xx
 *                           while paused starts the new music
 *     $0001                 the stream fades out over 187 frames, then stops
 *                           (the original's fade, research/inv-003)
 *     $02xx                 a voice: SFX.PAK entry 5 + xx (Z80 sample $8A +
 *                           xx; $81-$85 are entries 0-4, $86-$89 are not
 *                           packed) on the voice slot, replacing the last
 *     $04xx, $06xx, $07xx   a sound effect: the native driver's request
 *                           ($040008) starts it on the FM or PSG effect
 *                           channel by the header's priority (INV-003);
 *                           counted (effects). $03xx and $05xx (the game
 *                           sends neither) are only counted.
 *   sor2_sound_driver(e)    $040000 and $040004, the VBlank handler's
 *                           driver frame: counted. $040000 (the music
 *                           channels) is not run: the stream plays them.
 *                           $040004 runs the effect channels natively.
 *                           $04000C, the driver's start at reset: the
 *                           music stops and the native driver starts.
 *
 * The native driver keeps its state in the driver's work RAM ($FFA000-),
 * as the original does; its YM2612 and PSG writes become slot settings
 * (sat_audio_fx_*) once a frame in sor2_sat_sound_frame. The music's
 * blocks stay idle, so an effect's end hands nothing back to them.
 * FRAME_SECTOR_LIMIT is 1 in this build (sat_audio.c): a frame's stream
 * work moves at most one sector (two for a start's header and loop
 * head). A music start does not block: it starts the CD read
 * (sat_audio_bgm_start) and the next frames' sat_audio_update
 * calls read the header and loop head, copy the head into Sound RAM and
 * prime the FIFO before the stream plays; music and playing count it once
 * it plays (music_missing if it fails). The Slave SH-2
 * stays stopped (sat_hw_init's SSHOFF; nothing here starts it).
 */
#include "sor2_sat.h"

#include "sat_audio.h"
#include "sor2_game.h"
#include "sor2_snd.h"

enum {
    DRIVER_FRAME = 0x040000u,
    DRIVER_FRAME2 = 0x040004u,
    DRIVER_START = 0x04000Cu,
    NO_REQUEST = 0xFFFFu,
    VOICE_ENTRY0 = 5u,
    FADE_FRAMES = 187u,
};

static sor2_sat_sound_stats_t s_stats;
static uint16_t s_pending = NO_REQUEST; /* music to start, 0 to stop */
static uint16_t s_starting;               /* the request whose stream is starting, 0 if none */
static uint16_t s_hold = NO_REQUEST;      /* the frame's last $0000 / $0001 / $0002 */
static uint16_t s_music;                  /* the last $01xx request, 0 after a fade or a start */
static int s_switch = -1;                 /* the mode to switch to, -1 none */

static void fx_ym(void *ctx, uint8_t port, uint8_t value) { (void)ctx; sat_audio_fx_ym(port, value); }
static void fx_psg(void *ctx, uint8_t value) { (void)ctx; sat_audio_fx_psg(value); }
/* The Z80 is not there: its sample byte plays from SFX.PAK (Synthesized
 * only), its "playing" flag answers from that, and the rest reads 0. */
static void fx_z80_w8(void *ctx, uint16_t addr, uint8_t value) {
    (void)ctx;
    if (addr == 0x1FFFu && value >= 0x81u && (value <= 0x85u || value >= 0x8Au)) {
        (void)sat_audio_fx_sample(value <= 0x85u ? value - 0x81u : value - 0x85u);
    }
}
static uint8_t fx_z80_r8(void *ctx, uint16_t addr) {
    (void)ctx;
    return addr == 0x1FF6u && sat_audio_fx_sample_playing() ? 1u : 0u;
}
static const sor2_snd_io_t k_fx_io = { fx_ym, fx_psg, fx_z80_w8, fx_z80_r8, 0 };

static bool synth(void) { return sat_audio_mode() == SAT_AUDIO_SYNTHESIZED; }

void sor2_sound_request(uint16_t request) {
    s_stats.requests++;
    s_stats.last_request = request;
    if ((request & 0xFF00u) == 0x0100u) {
        s_music = request;
    } else if (request == 0x0001u) {
        s_music = 0u;
    }
    if (synth()) {
        s_stats.effects += request >= 0x0300u;
        sor2_snd_set_io(&k_fx_io);
        sor2_snd_request(request);
    } else if (request <= 0x0002u) {
        s_stats.stops += request != 0x0002u;
        s_hold = request;
    } else if ((request & 0xFF00u) == 0x0100u) {
        s_pending = request;
        s_hold = NO_REQUEST; /* the new music ends a pause or fade */
    } else if ((request & 0xFF00u) == 0x0200u) {
        s_stats.voices += sat_audio_voice_play(VOICE_ENTRY0 + (request & 0xFFu));
    } else {
        const unsigned kind = request >> 8;
        if (kind == 0x04u || kind == 0x06u || kind == 0x07u) {
            sor2_snd_set_io(&k_fx_io);
            sor2_snd_request(request);
        }
        s_stats.effects++;
    }
}

void sor2_sound_driver(uint32_t entry) {
    if (entry == DRIVER_FRAME || entry == DRIVER_FRAME2) {
        s_stats.driver_frames++;
        sor2_snd_set_io(&k_fx_io);
        if (entry == DRIVER_FRAME2) {
            sor2_snd_effects();
        } else if (synth()) {
            sor2_snd_frame();
        }
    } else if (entry == DRIVER_START) {
        s_pending = synth() ? NO_REQUEST : 0u;
        s_music = 0u;
        sor2_snd_set_io(&k_fx_io);
        sor2_snd_reset();
    } else {
        sor2_outside_slice(entry);
    }
}

void sor2_sat_sound_switch(sat_audio_mode_t mode) { s_switch = (int)mode; }

void sor2_sat_sound_use_driver(void) { sor2_snd_set_io(&k_fx_io); }

/*
 * The switch: a full sound reset into the new mode, then the driver's start
 * ($04000C) and the music again. shortcut: a pause or fade in progress and
 * the effects playing are not carried over (the music restarts from its
 * start); enough for a menu switch, revisit if the switch moves in-game.
 */
static void do_switch(sat_audio_mode_t mode) {
    sat_audio_mode_report_t rep;
    const bool ok = sat_audio_set_mode(mode, &rep);
    s_stats.switches++;
    s_stats.switch_tries = rep.tries;
    s_stats.switch_bank_crc = rep.bank_crc;
    s_stats.switch_pak_crc = rep.pak_crc;
    s_stats.switch_failures += !ok || (mode == SAT_AUDIO_STREAMED && rep.bank_crc != rep.pak_crc);
    s_stats.playing = 0u;
    s_starting = 0u;
    s_hold = NO_REQUEST;
    sor2_snd_set_io(&k_fx_io);
    sor2_snd_reset();
    if (mode == SAT_AUDIO_SYNTHESIZED) {
        s_pending = NO_REQUEST;
        if (s_music != 0u) sor2_snd_request(s_music);
    } else {
        s_pending = s_music != 0u ? s_music : NO_REQUEST;
    }
}

void sor2_sat_sound_frame(void) {
    if (s_switch >= 0) {
        do_switch((sat_audio_mode_t)s_switch);
        s_switch = -1;
    }
    if (s_pending != NO_REQUEST) {
        const uint16_t r = s_pending;
        s_pending = NO_REQUEST;
        s_starting = 0u;
        if (r == 0u) {
            sat_audio_bgm_stop();
            s_stats.playing = 0u;
        } else {
            static const char k_hex[] = "0123456789ABCDEF";
            char path[] = "AUDIO/S2_xx.ADP";
            path[9] = k_hex[(r >> 4) & 0xFu];
            path[10] = k_hex[r & 0xFu];
            s_stats.playing = 0u;
            if (sat_audio_bgm_start(path)) {
                s_starting = r;
            } else {
                sat_audio_bgm_stop();
                s_stats.music_missing++;
            }
        }
    }
    if (s_hold != NO_REQUEST) {
        if (s_hold == 0x0001u) {
            sat_audio_bgm_fade(FADE_FRAMES);
        } else {
            sat_audio_bgm_pause(s_hold == 0x0000u);
        }
        s_hold = NO_REQUEST;
    }
    sat_audio_fx_flush();
    sat_audio_update();
    if (s_starting != 0u) {
        const sat_audio_bgm_state_t st = sat_audio_bgm_state();
        if (st == SAT_BGM_PLAYING) {
            s_stats.music++;
            s_stats.playing = s_starting;
            s_starting = 0u;
        } else if (st != SAT_BGM_STARTING) {
            sat_audio_bgm_stop();
            s_stats.music_missing++;
            s_starting = 0u;
        }
    }
}

const sor2_sat_sound_stats_t *sor2_sat_sound_stats(void) { return &s_stats; }
