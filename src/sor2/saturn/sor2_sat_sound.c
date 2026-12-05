/*
 * SoR2's sound boundary on the Saturn (M2.2b slice), Streamed mode only
 * (master plan §4.1): the 68000 driver is not run.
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
 *     $0000, $0001          the music stops (stop, fade; the fade is not
 *                           modelled yet)
 *     anything else         a sound effect or voice: counted (effects).
 *                           TODO: SFX.PAK's samples on slots 2-27 need the
 *                           request-to-sample table (M2.3).
 *   sor2_sound_driver(e)    $040000 and $040004, the VBlank handler's
 *                           driver frame: counted, nothing to do (the 68EC000
 *                           decodes the stream). $04000C, the driver's
 *                           start at reset: the music stops.
 *
 * The 68000 driver's work RAM is not written (host parity runs the real
 * driver; no lifted routine reads its state in the slice).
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

enum {
    DRIVER_FRAME = 0x040000u,
    DRIVER_FRAME2 = 0x040004u,
    DRIVER_START = 0x04000Cu,
    NO_REQUEST = 0xFFFFu,
};

static sor2_sat_sound_stats_t s_stats;
static uint16_t s_pending = NO_REQUEST; /* music to start, 0 to stop */
static uint16_t s_starting;               /* the request whose stream is starting, 0 if none */

void sor2_sound_request(uint16_t request) {
    s_stats.requests++;
    s_stats.last_request = request;
    if (request == 0x0000u || request == 0x0001u) {
        s_stats.stops++;
        s_pending = 0u;
    } else if ((request & 0xFF00u) == 0x0100u) {
        s_pending = request;
    } else {
        s_stats.effects++;
    }
}

void sor2_sound_driver(uint32_t entry) {
    if (entry == DRIVER_FRAME || entry == DRIVER_FRAME2) {
        s_stats.driver_frames++;
    } else if (entry == DRIVER_START) {
        s_pending = 0u;
    } else {
        sor2_outside_slice(entry);
    }
}

void sor2_sat_sound_frame(void) {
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
