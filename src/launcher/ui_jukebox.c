#include "ui_jukebox.h"

#include <stddef.h>
#include <string.h>

#include <yaul.h>

#include "jukebox_model.h"
#include "sat_audio.h"
#include "sat_cd.h"
#include "sat_diag.h"
#include "sat_hw.h"
#include "sat_pad.h"
#include "sat_pak.h"
#include "sat_video.h"
#include "sor1_game.h"
#include "sor1_sat.h"
#include "sor2_game.h"
#include "sor2_sat.h"
#include "sor_game_mem.h"
#include "ui_shelf.h"

static uint16_t clock(void) { return cpu_frt_count_get(); }

static room_t s_room;
static sat_sound_provider_t s_provider; /* the game chosen, with the songs the disc has */
static uint8_t s_catalog[4096] __attribute__((aligned(4)));
static bool s_listed;       /* the lists are made: once a boot */
static const char *s_core;  /* the CORE pack in g_core_pak, NULL none */

/* --- sound --- */

/* A driver asked for cartridge bytes that its CORE pack does not hold (a game
 * halts here): it reads zeros, and the run's evidence counts it. */
const uint8_t *
sor2_fault(uint32_t addr, uint32_t len)
{
    static const uint8_t zeros[256];
    (void)addr;
    (void)len;
    sat_diag()->room_faults++;
    return zeros;
}

const uint8_t *
sor1_fault(uint32_t addr, uint32_t len)
{
    return sor2_fault(addr, len);
}

/* An entry that a driver does not have. */
void
sor2_outside_slice(uint32_t pc)
{
    (void)pc;
    sat_diag()->room_faults++;
}

void
sor1_outside_slice(uint32_t pc)
{
    sor2_outside_slice(pc);
}

/* A pack whole into `to`; its size, or 0. */
static uint32_t
load(const char *path, void *to, uint32_t room)
{
    sat_pak_loc_t loc;
    if (!sat_pak_find(path, &loc) || sat_pak_sector_round(loc.size) > room || !sat_pak_read(loc.fad, loc.size, to)) {
        return 0u;
    }
    cpu_cache_purge();
    return loc.size;
}

/* The driver's data, once. */
static bool
have_core(const room_game_t *g)
{
    const char *const path = g->core_pak;
    if (s_core != path) {
        s_core = NULL;
        const uint32_t size = load(path, g_core_pak, sizeof(g_core_pak));
        if (size == 0u || (g->number == 1u ? sor1_open_core : sor2_open_core)(g_core_pak, size) != SAT_SPAK_OK) {
            return false;
        }
        s_core = path;
        sat_diag()->room_core_loads++;
    }
    return true;
}

/* A song's counters into the evidence before the next one clears them. */
static void
note_song(void)
{
    sat_diag_t *const d = sat_diag();
    static room_errors_t e;
    sat_audio_status_t st;
    sat_audio_status(&st);
    e.cd_errors = d->room_cd_errors; /* they outlive a launch */
    e.starves = d->room_starves;
    e.slips = d->room_slips;
    room_note(&e, &st, sat_audio_mode() == SAT_AUDIO_SYNTHESIZED);
    d->room_cd_errors = e.cd_errors;
    d->room_starves = e.starves;
    d->room_slips = e.slips;
}

/* The CD block's fault says more, and a photo of it helps. */
static const char *
unread(const char *what)
{
    return sat_cd_faults()->faults != 0u ? sat_cd_fault_line() : what;
}

/* The full reset into the room's mode. */
static void
change_mode(void)
{
    sat_diag_t *const d = sat_diag();
    if (s_room.mode == SAT_AUDIO_SYNTHESIZED && !have_core(&s_room.games[s_room.game])) {
        s_room.mode = SAT_AUDIO_STREAMED; /* stay: the song starts again */
        s_room.message = unread("SYNTHESIZED SOUND CANNOT BE READ");
    }
    const uint32_t v0 = sat_video_stats()->vblank_in;
    sat_audio_mode_report_t rep;
    (void)sat_sound_audition_mode((sat_audio_mode_t)s_room.mode, &rep);
    const uint32_t vblanks = sat_video_stats()->vblank_in - v0;
    bool ok = rep.tries != 0u;
    if (!ok) {
        s_room.message = "THE SOUND PROCESSOR DOES NOT ANSWER";
    } else if (s_room.mode == SAT_AUDIO_STREAMED && s_provider.sfx_count != 0u) {
        d->room_bank_crc = rep.bank_crc;
        d->room_pak_crc = rep.pak_crc;
        ok = rep.bank_bytes != 0u && rep.bank_crc == rep.pak_crc;
        if (!ok) {
            s_room.message = unread("SFX.PAK CANNOT BE READ");
            s_provider.sfx_count = 0u;
        }
    }
    s_room.sample_count = (uint8_t)(s_provider.sfx_count + (s_room.mode == SAT_AUDIO_SYNTHESIZED ? s_provider.effect_count : 0u));
    s_room.sample = s_room.sample < s_room.sample_count ? s_room.sample : 0u;
    d->room_switches++;
    d->room_switch_fails += !ok;
    if (vblanks > d->room_switch_vblanks) {
        d->room_switch_vblanks = vblanks;
    }
}

/* The chosen game's songs, SFX.PAK and driver, in Streamed mode. */
static void
load_game(void)
{
    static const sat_sound_provider_t none = { .game = "SoR3" };
    const room_game_t *const g = &s_room.games[s_room.game];
    const sat_sound_provider_t *const p = g->number == 1u ? &g_sor1_sound_provider : g->number == 2u ? &g_sor2_sound_provider : &none;
    (void)sat_audio_init(g->sfx_pak);
    s_room.sample = 0u;
    s_provider = (sat_sound_provider_t) {
        p->game, g->sfx_pak, &s_room.tracks[g->first], g->count, (uint8_t)sat_audio_sfx_count(),
        p->synth_start, p->synth_frame, p->synth_effect, p->effect_count,
    };
    change_mode();
}

/* A load or a full reset took several frames and ended anywhere in one: the
 * next frame counts from the VBlank. */
static void
loaded(void)
{
    sat_video_wait_vblank();
    ui_frame_start();
}

static void
act(unsigned what)
{
    sat_diag_t *const d = sat_diag();
    if ((what & (ROOM_DO_PLAY | ROOM_DO_STOP | ROOM_DO_MODE)) != 0u) {
        note_song();
    }
    if ((what & (ROOM_DO_STOP | ROOM_DO_MODE)) != 0u) {
        sat_sound_audition_stop(&s_provider);
    }
    if ((what & ROOM_DO_GAME) != 0u) {
        load_game();
    }
    if ((what & ROOM_DO_MODE) != 0u) {
        change_mode();
    }
    if ((what & (ROOM_DO_GAME | ROOM_DO_MODE)) != 0u) {
        loaded();
    }
    if ((what & ROOM_DO_PLAY) != 0u) {
        const bool ok = sat_sound_audition_track(&s_provider, s_room.playing, (sat_audio_mode_t)s_room.mode);
        room_started(&s_room, ok);
        d->room_fails += !ok;
    }
    if ((what & ROOM_DO_SAMPLE) != 0u) {
        const bool ok = sat_sound_audition_sfx(&s_provider, s_room.sample);
        *(s_room.sample < s_provider.sfx_count ? &d->room_samples : &d->room_effects) += ok;
    }
}

const char *
ui_jukebox_open(const uint8_t *manifest, uint32_t size)
{
    static sat_spak_t catalog;
    sat_diag_t *const d = sat_diag();
    if (!s_listed) {
        const uint32_t n = load("GALLERY/SNDROOM.PAK", s_catalog, sizeof(s_catalog));
        room_init(&s_room, manifest, size, sat_spak_open(&catalog, s_catalog, n) == SAT_SPAK_OK ? &catalog : NULL);
        s_listed = true;
        for (unsigned g = 0; g < s_room.game_count; g++) {
            s_room.game = s_room.games[g].number == 2u ? (uint8_t)g : s_room.game; /* the one with both modes first */
            d->room_songs += s_room.games[g].count;
        }
    }
    const char *shut = NULL;
    if (s_room.game_count == 0u) {
        shut = "NO SONGS ON THIS DISC";
    } else {
        s_room.mode = SAT_AUDIO_STREAMED;
        s_room.message = NULL;
        load_game();
        d->room_opens++;
    }
    loaded();
    return shut;
}

/* --- meters --- */

#define SCSP_REGS 0x25B00000UL
#define SCSP_MIX  0x16UL  /* a slot's DISDL and DIPAN */
#define SCSP_SOUS 0x600UL /* the sound stack: every slot's last two samples */
#define PASSES 6u         /* over the slots that are heard: 12 samples, about 0.4 ms */

#define HEARD 256        /* a slot sounds: over -42 dB of full scale */

static uint8_t s_level[2]; /* lit segments, left and right */

/* What the SCSP mixes right now, both modes alike: the slots' own output
 * samples by their direct send and pan. A falling meter falls a segment every
 * second frame. True when a slot other than the samples' (Synthesized) sounds. */
static bool
levels_frame(void)
{
    sat_diag_t *const d = sat_diag();
    uint8_t slot[32];
    uint16_t mix[32];
    unsigned n = 0u;
    for (unsigned i = 0; i < 32u; i++) {
        mix[n] = MEMORY_READ(16, SCSP_REGS + 0x20u * i + SCSP_MIX);
        if (mix[n] >> 13 != 0u) {
            slot[n++] = (uint8_t)i;
        }
    }
    int32_t peak[2] = { 0, 0 };
    bool music = false;
    for (unsigned pass = 0; pass < 2u * PASSES; pass++) {
        int32_t sum[2] = { 0, 0 };
        for (unsigned i = 0; i < n; i++) {
            const uint32_t at = SCSP_REGS + SCSP_SOUS + 2u * (slot[i] + 32u * (pass & 1u));
            const int16_t sample = (int16_t)MEMORY_READ(16, at);
            room_mix(mix[i], sample, sum);
            music |= slot[i] != SAT_AUDIO_SYNTH_PCM_SLOT && (sample >= HEARD || sample <= -HEARD);
        }
        for (unsigned k = 0; k < 2u; k++) {
            const int32_t v = sum[k] < 0 ? -sum[k] : sum[k];
            peak[k] = v > peak[k] ? v : peak[k];
        }
    }
    bool moved = false;
    for (unsigned k = 0; k < 2u; k++) {
        const unsigned now = room_segments(peak[k]), was = s_level[k];
        s_level[k] = (uint8_t)(now >= was ? now : was - (d->room_frames & 1u));
        moved |= s_level[k] != was;
    }
    d->room_level_moves += moved;
    d->room_level_max_l = s_level[0] > d->room_level_max_l ? s_level[0] : d->room_level_max_l;
    d->room_level_max_r = s_level[1] > d->room_level_max_r ? s_level[1] : d->room_level_max_r;
    return music;
}

#define METER_X 40
#define METER_Y 145 /* the left one; the right one 16 lines below */

static void
draw_meters(void)
{
    ui_list_begin();
    for (int16_t k = 0; k < 2; k++) {
        const int16_t y = (int16_t)(METER_Y + 16 * k);
        ui_rect(METER_X - 2, (int16_t)(y - 2), 17 * (int16_t)ROOM_SEGMENTS + 2, 10, 0x8000u | 6u << 10 | 2u << 5 | 2u);
        for (int16_t i = 0; i < s_level[k]; i++) {
            const uint16_t colour = i < 9 ? 0x8000u | 8u << 10 | 26u << 5 | 6u
                : i < 12 ? 0x8000u | 4u << 10 | 26u << 5 | 30u : 0x8000u | 5u << 10 | 6u << 5 | 31u;
            ui_rect((int16_t)(METER_X + 17 * i), y, 15, 6, colour);
        }
    }
}

/* --- text (no printf: it is too slow for a frame that also feeds the stream) --- */

static char *
digits(char *p, unsigned v, unsigned width)
{
    char buf[10];
    unsigned n = 0u;
    do {
        buf[n++] = (char)('0' + v % 10u);
        v /= 10u;
    } while ((v != 0u || n < width) && n < sizeof(buf));
    while (n != 0u) {
        *p++ = buf[--n];
    }
    return p;
}

/* In capitals, as the shelf's text: the font's small letters touch the row below. */
static char *
text(char *p, const char *str)
{
    for (; *str != '\0'; str++) {
        *p++ = (char)(*str >= 'a' && *str <= 'z' ? *str - 'a' + 'A' : *str);
    }
    return p;
}

#define ROWS_SHOWN 9u
#define LEFT 2u
#define WIDTH 36u

static void
draw_text(void)
{
    static const char *const states[] = { "STOPPED", "STARTING", "PLAYING", "ENDED" };
    const room_game_t *const g = &s_room.games[s_room.game];
    char line[48];
    ui_text_clear();
    ui_centre(1u, PAL_WHITE, "SOUND ROOM");
    ui_bar(3u, LEFT, WIDTH, PAL_YELLOW, shelf_title(g->number - 1u, SHELF_NONE));
    if (s_room.game_count > 1u) {
        ui_put(3u, LEFT + 22u, PAL_GREY, true, "Z: OTHER GAME");
    }
    unsigned top = s_room.song > ROWS_SHOWN / 2u ? s_room.song - ROWS_SHOWN / 2u : 0u;
    if (g->count <= ROWS_SHOWN) {
        top = 0u;
    } else if (top > g->count - ROWS_SHOWN) {
        top = g->count - ROWS_SHOWN;
    }
    for (unsigned i = 0; i < ROWS_SHOWN; i++) {
        const unsigned song = top + i;
        if (song >= g->count) {
            ui_bar(5u + i, LEFT, WIDTH, PAL_WHITE, "");
            continue;
        }
        char *p = text(line, song == s_room.playing ? "> " : "  ");
        p = text(digits(p, song + 1u, 2u), "  ");
        *text(p, room_title(&s_room, song)) = '\0';
        ui_bar(5u + i, LEFT, WIDTH,
            song == s_room.song ? PAL_BAR : song == s_room.playing ? PAL_YELLOW : PAL_WHITE, line);
    }
    *text(text(line, "BY "), room_composer(room_song(&s_room, s_room.song))) = '\0';
    ui_bar(14u, LEFT, WIDTH, PAL_GREY, line);
    ui_bar(15u, LEFT, WIDTH, PAL_WHITE, s_room.mode == SAT_AUDIO_STREAMED ? "STREAMED" : "SYNTHESIZED");
    ui_put(15u, LEFT + 13u, PAL_WHITE, true, states[s_room.state]);
    char *p = digits(line, s_room.seconds / 60u, 1u);
    *p++ = ':';
    *digits(p, s_room.seconds % 60u, 2u) = '\0';
    ui_put(15u, LEFT + 22u, PAL_YELLOW, true, line);
    *digits(text(line, "LOOP "), s_room.loops, 1u) = '\0';
    ui_put(15u, LEFT + 28u, PAL_YELLOW, true, line);
    ui_put(18u, 3u, PAL_WHITE, false, "L");
    ui_put(20u, 3u, PAL_WHITE, false, "R");
    if (s_room.sample_count != 0u) {
        const bool sample = s_room.sample < s_provider.sfx_count;
        const unsigned first = sample ? 0u : s_provider.sfx_count; /* the effects follow the samples */
        p = digits(text(line, sample ? "SAMPLE " : "EFFECT "), s_room.sample - first + 1u, 2u);
        *digits(text(p, " OF "), sample ? s_provider.sfx_count : s_provider.effect_count, 2u) = '\0';
        ui_centre(22u, PAL_WHITE, line);
    }
    ui_centre(23u, PAL_GREY, "UP DOWN: SONG   LEFT RIGHT: SAMPLE");
    ui_centre(24u, PAL_GREY, "A: PLAY   L R: SKIP   START: STOP");
    ui_centre(25u, PAL_GREY, "X: SAMPLE  Y: SOUND MODE  B: BACK");
    if (s_room.message != NULL) {
        ui_centre(26u, PAL_RED, s_room.message);
    }
    ui_text_show();
}

/* --- frames --- */

#define SETTLED 8u /* frames after a Synthesized start: the song before is silent, the driver runs */
#define BUSY_TICKS 450u /* FRT/128 of the 1,500; the text takes about 600 */

bool
ui_jukebox_frame(uint16_t pressed, bool leave)
{
    static struct {
        uint32_t seconds, loops;
        const char *message;
        uint8_t state;
        bool there;
    } told; /* what the clock line was made from; presses change the rest */
    static bool noted; /* Synthesized: the song started last is in the evidence */
    sat_diag_t *const d = sat_diag();
    uint16_t t0 = cpu_frt_count_get();

    unsigned what = room_step(&s_room, pressed);
    if (leave) {
        what |= room_step(&s_room, SAT_BTN_B);
    }
    act(what);
    if ((what & (ROOM_DO_GAME | ROOM_DO_MODE)) != 0u) {
        t0 = cpu_frt_count_get();
    }
    if ((what & ROOM_DO_LEAVE) != 0u) {
        (void)sat_hw_sound_start(NULL, 0u); /* the launcher's idle program, as at boot */
        d->room_leaves++;
        s_level[0] = s_level[1] = 0u;
        told.there = false;
        loaded();
        return true;
    }
    sat_sound_audition_frame(&s_provider, clock);

    const uint8_t was = s_room.state;
    sat_audio_status_t st;
    sat_audio_status(&st);
    noted &= (what & ROOM_DO_PLAY) == 0u;
    const uint32_t waited = s_room.frames;
    if (room_frame(&s_room, sat_audio_bgm_state(), &st)) {
        s_room.message = unread(s_room.message);
        sat_sound_audition_stop(&s_provider);
        d->room_fails++;
    } else if (s_room.mode == SAT_AUDIO_STREAMED && was == ROOM_STARTING && s_room.state != ROOM_STARTING) {
        d->room_starts++;
        const uint32_t bit = 1u << (s_room.playing & 31u);
        if (s_room.games[s_room.game].number == 1u) {
            d->room_heard_sor1 |= bit;
        } else {
            d->room_heard_sor2 |= bit;
        }
        d->room_start_frames = waited > d->room_start_frames ? waited : d->room_start_frames;
    }
    d->room_loops_max = s_room.loops > d->room_loops_max ? s_room.loops : d->room_loops_max;

    /* One of the two a frame, neither after a long tick of the driver: they wait
     * for the next frame, the song does not. */
    told.there &= pressed == 0u;
    const bool same = told.there && told.seconds == s_room.seconds && told.loops == s_room.loops &&
        told.state == s_room.state && told.message == s_room.message;
    const bool busy = (uint16_t)(cpu_frt_count_get() - t0) > BUSY_TICKS;
    if (!same && !busy) {
        draw_text();
        told.there = true;
        told.seconds = s_room.seconds;
        told.loops = s_room.loops;
        told.state = s_room.state;
        told.message = s_room.message;
    } else if (!busy && levels_frame() && !noted && s_room.mode == SAT_AUDIO_SYNTHESIZED &&
        s_room.playing != ROOM_NONE && s_room.frames >= SETTLED) {
        noted = true;
        d->room_starts++;
        *(s_room.games[s_room.game].number == 1u ? &d->room_heard_synth1 : &d->room_heard_synth) |= 1u << (s_room.playing & 31u);
    }
    draw_meters();
    ui_commit((ui_counts_t *)&d->room_frames);
    return false;
}
