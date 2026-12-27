#include "jukebox_model.h"

#include <stddef.h>
#include <string.h>

#include "sat_pad.h"
#include "shelf_model.h"

#define RATE 32000u /* an .ADP's samples a second (tools/pack/adp.py) */

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

/* SNDROOM.PAK's record (tools/pack/pack_gallery.py): u16 request, u8 composers,
 * u8 0, char title[36]. */
#define RECORD 40u

static void
name_song(room_song_t *s, sat_sound_track_t *t, const sat_spak_t *catalog, uint32_t id)
{
    uint32_t size = 0u, shape;
    const uint8_t *const e = catalog != NULL ? sat_spak_entry(catalog, id, &size, &shape) : NULL;
    if (e != NULL && size == RECORD && e[RECORD - 1u] == 0u) {
        t->request = (uint16_t)be16(e);
        s->composers = e[2];
        s->title = (const char *)e + 4;
    }
}

void
room_init(room_t *r, const uint8_t *m, uint32_t size, const sat_spak_t *catalog)
{
    static const struct {
        uint8_t game;
        const char *sfx, *core;
    } k_packs[] = { /* a game's first ones on the disc */
        { 1u, "SOR1/SFX.PAK", "SOR1/CORE.PAK" },
        { 2u, "SOR2/SFX.PAK", "SOR2/CORE_US.PAK" },
        { 2u, "SOR2J/SFX.PAK", "SOR2J/CORE_US.PAK" },
        { 3u, "SOR3/SFX.PAK", NULL },
        { 3u, "SOR3/SFX_JP.PAK", NULL },
    };
    memset(r, 0, sizeof(*r));
    r->playing = ROOM_NONE;
    const uint32_t at = shelf_manifest_extension(m, size);
    if (at == 0u) {
        return;
    }
    const uint32_t files = be16(m + at + 6u), songs = be16(m + at + 8u);
    const uint8_t *const file = m + at + 12u + 8u * be16(m + at + 4u);
    const uint8_t *const track = file + 32u * files;
    unsigned n = 0u;
    for (uint8_t number = 1u; number <= ROOM_GAMES; number++) {
        room_game_t *const g = &r->games[r->game_count];
        g->number = number;
        g->first = (uint8_t)n;
        for (uint32_t i = 0; i < songs && n < ROOM_SONGS; i++) {
            const uint8_t *const t = track + 20u * i;
            /* "AUDIO/S2_13.ADP" */
            if (t[0] != number || be16(t + 2) >= files ||
                memcmp(file + 32u * be16(t + 2), "AUDIO/S", 7u) != 0) {
                continue;
            }
            memcpy(r->tracks[n].name, file + 32u * be16(t + 2) + 6u, 5u);
            r->songs[n].loop_start = be32(t + 4);
            r->songs[n].loop_end = be32(t + 8);
            r->songs[n].total = be32(t + 12);
            r->songs[n].loops = (t[19] & 1u) != 0u && be32(t + 8) > be32(t + 4);
            name_song(&r->songs[n], &r->tracks[n], catalog, (uint32_t)number << 8 | t[1]);
            n++;
        }
        g->count = (uint8_t)(n - g->first);
        if (g->count == 0u) {
            continue;
        }
        for (unsigned k = 0; k < sizeof(k_packs) / sizeof(k_packs[0]) && g->sfx_pak == NULL; k++) {
            for (uint32_t i = 0; i < files && k_packs[k].game == number; i++) {
                if (strncmp((const char *)file + 32u * i, k_packs[k].sfx, 24u) == 0) {
                    g->sfx_pak = k_packs[k].sfx;
                    g->core_pak = k_packs[k].core;
                }
            }
        }
        r->game_count++;
    }
}

const room_song_t *
room_song(const room_t *r, unsigned song)
{
    return &r->songs[r->games[r->game].first + song];
}

const char *
room_title(const room_t *r, unsigned song)
{
    const char *const title = room_song(r, song)->title;
    return title != NULL ? title : r->tracks[r->games[r->game].first + song].name;
}

const char *
room_composer(const room_song_t *s)
{
    static const char *const names[4] = {
        "COMPOSER NOT KNOWN", "YUZO KOSHIRO", "MOTOHIRO KAWASHIMA", "Y. KOSHIRO AND M. KAWASHIMA",
    };
    return names[s->composers & 3u];
}

/* `n` choices, one step on or back, round the end. */
static uint8_t
turn(uint8_t v, unsigned n, bool on)
{
    return (uint8_t)((v + (on ? 1u : n - 1u)) % n);
}

static void
forget(room_t *r)
{
    r->playing = ROOM_NONE;
    r->state = ROOM_STOPPED;
    r->frames = r->seconds = r->loops = 0u;
}

/* The chosen song, unless this mode cannot play it. */
static unsigned
play(room_t *r)
{
    if (r->mode == SAT_AUDIO_SYNTHESIZED && room_song(r, r->song)->title == NULL) {
        r->message = "THIS SONG'S NUMBER IS NOT KNOWN";
        return 0u;
    }
    forget(r);
    r->playing = r->song;
    r->state = ROOM_STARTING;
    return ROOM_DO_PLAY;
}

unsigned
room_step(room_t *r, uint16_t pressed)
{
    if (pressed == 0u) {
        return 0u;
    }
    const room_game_t *const g = &r->games[r->game];
    r->message = NULL;
    if ((pressed & SAT_BTN_B) != 0u) {
        forget(r);
        return ROOM_DO_STOP | ROOM_DO_LEAVE;
    }
    if ((pressed & SAT_BTN_START) != 0u) {
        forget(r);
        return ROOM_DO_STOP;
    }
    if ((pressed & SAT_BTN_Y) != 0u) {
        if (r->mode == SAT_AUDIO_STREAMED && g->core_pak == NULL) {
            r->message = "NO SYNTHESIZED SOUND FOR THIS GAME";
            return 0u;
        }
        if (r->mode == SAT_AUDIO_STREAMED && r->playing != ROOM_NONE && room_song(r, r->playing)->title == NULL) {
            r->message = "THIS SONG'S NUMBER IS NOT KNOWN";
            return 0u; /* it goes on Streamed */
        }
        r->mode = r->mode == SAT_AUDIO_STREAMED ? SAT_AUDIO_SYNTHESIZED : SAT_AUDIO_STREAMED;
        if (r->playing == ROOM_NONE) {
            return ROOM_DO_MODE;
        }
        r->song = r->playing; /* the same song in the other mode, from its start */
        return ROOM_DO_MODE | play(r);
    }
    if ((pressed & SAT_BTN_Z) != 0u) {
        if (r->game_count < 2u) {
            r->message = "NO OTHER GAME'S SOUND ON THIS DISC";
            return 0u;
        }
        r->game = turn(r->game, r->game_count, true);
        r->song = r->sample = r->sample_count = 0u;
        r->mode = SAT_AUDIO_STREAMED;
        forget(r);
        return ROOM_DO_STOP | ROOM_DO_GAME;
    }
    if ((pressed & (SAT_BTN_A | SAT_BTN_C)) != 0u) {
        return play(r);
    }
    const uint16_t skip = pressed & (SAT_BTN_L | SAT_BTN_R); /* both: the soft return's */
    if (skip == SAT_BTN_L || skip == SAT_BTN_R) {
        r->song = turn(r->song, g->count, skip == SAT_BTN_R);
        return play(r);
    }
    if ((pressed & (SAT_BTN_UP | SAT_BTN_DOWN)) != 0u) {
        r->song = turn(r->song, g->count, (pressed & SAT_BTN_DOWN) != 0u);
        return 0u;
    }
    if (r->sample_count == 0u) {
        if ((pressed & (SAT_BTN_X | SAT_BTN_LEFT | SAT_BTN_RIGHT)) != 0u) {
            r->message = "NO SAMPLES CAN BE READ FOR THIS GAME";
        }
        return 0u;
    }
    if ((pressed & SAT_BTN_X) != 0u) {
        return ROOM_DO_SAMPLE;
    }
    if ((pressed & (SAT_BTN_LEFT | SAT_BTN_RIGHT)) != 0u) {
        r->sample = turn(r->sample, r->sample_count, (pressed & SAT_BTN_RIGHT) != 0u);
    }
    return 0u;
}

void
room_started(room_t *r, bool started)
{
    if (!started) {
        forget(r);
        r->message = "THIS SONG CANNOT BE PLAYED";
    }
}

bool
room_frame(room_t *r, sat_audio_bgm_state_t state, const sat_audio_status_t *st)
{
    if (r->state != ROOM_STARTING && r->state != ROOM_PLAYING) {
        return false;
    }
    const room_song_t *const s = room_song(r, r->playing);
    r->frames++;
    if (r->mode == SAT_AUDIO_SYNTHESIZED) {
        /* The driver has no loop signal: its tempo is a step a frame, 60 to the
         * song's second, so the .ADP's loop points say where it is. */
        const uint32_t at = r->frames / 3u * 1600u + r->frames % 3u * 1600u / 3u;
        r->state = !s->loops && at >= s->total ? ROOM_ENDED : ROOM_PLAYING;
        r->loops = s->loops && at >= s->loop_end ? 1u + (at - s->loop_end) / (s->loop_end - s->loop_start) : 0u;
        r->seconds = r->frames / 60u;
        return false;
    }
    if (state == SAT_BGM_PLAYING) {
        r->state = st->playing == 2u ? ROOM_ENDED : ROOM_PLAYING;
        r->loops = st->wraps;
        r->seconds = st->pos / RATE;
        return false;
    }
    if (state == SAT_BGM_STARTING && r->frames < ROOM_START_LIMIT) {
        return false;
    }
    forget(r);
    r->message = "THIS SONG CANNOT BE READ";
    return true;
}

void
room_note(room_errors_t *e, const sat_audio_status_t *st, bool synthesized)
{
    e->cd_errors += synthesized ? 0u : st->cd_errors;
    e->starves += st->starves - (synthesized ? e->last_starves : 0u);
    e->slips += st->late - (synthesized ? e->last_slips : 0u);
    e->last_starves = synthesized ? st->starves : 0u;
    e->last_slips = synthesized ? st->late : 0u;
}

void
room_mix(uint16_t mix, int32_t sample, int32_t sum[2])
{
    const unsigned send = mix >> 13, pan = mix >> 8 & 0x1Fu, cut = pan & 0xFu;
    if (send == 0u) {
        return;
    }
    sample >>= 7u - send; /* 6 dB a step */
    int32_t less = cut == 0xFu ? 0 : sample >> cut / 2u; /* 3 dB a step, 15: nothing */
    if (cut % 2u != 0u) {
        less = less * 181 / 256;
    }
    const bool left = (pan & 0x10u) != 0u; /* the right side is the one cut */
    sum[0] += left ? sample : less;
    sum[1] += left ? less : sample;
}

unsigned
room_segments(int32_t peak)
{
    static const uint16_t at[ROOM_SEGMENTS] = { /* full scale less 3 dB each, the lowest -42 dB */
        260u, 368u, 519u, 734u, 1036u, 1464u, 2068u, 2920u, 4125u, 5827u, 8231u, 11627u, 16423u, 23198u,
    };
    unsigned n = 0u;
    while (n < ROOM_SEGMENTS && peak >= at[n]) {
        n++;
    }
    return n;
}
