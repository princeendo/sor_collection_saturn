/* The Sound Room's rules (M1.3-sound, src/launcher/jukebox_model.c).
 * Arguments: a MANIFEST.BIN with SoR1's and SoR2's songs, one with SoR1's alone,
 * SNDROOM.PAK, a disc with SoR2's packs of both cartridges, one with editions, three
 * games and more songs than the room holds, and one with SoR3's songs and only Japan's samples (tests/unit/test_jukebox_model.py builds them from
 * tools/pack/bgm_tables.json). Prints every listed song for that test. */
#include <stdio.h>
#include <string.h>

#include "jukebox_model.h"
#include "sat_pad.h"

static int failures;
#define CHECK(cond) do { if (!(cond)) { printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond); failures++; } } while (0)

static uint8_t both[8192], one[8192], catalog[8192], all[8192], three[8192], japan[8192];
static uint32_t both_size, one_size, all_size, three_size, japan_size;
static sat_spak_t pak;
static room_t r;

static uint32_t
load(const char *path, uint8_t *to)
{
    FILE *const f = fopen(path, "rb");
    const size_t n = f != NULL ? fread(to, 1, 8192u, f) : 0u;
    if (f != NULL) {
        (void)fclose(f);
    }
    return (uint32_t)n;
}

static void
start(void)
{
    room_init(&r, both, both_size, &pak);
    r.sample_count = 16u;
    CHECK(room_step(&r, SAT_BTN_Z) == (ROOM_DO_STOP | ROOM_DO_GAME)); /* SoR2 */
    CHECK(r.game == 1u && r.sample_count == 0u);
    r.sample_count = 58u;
}

static sat_audio_status_t
status(uint32_t playing, uint32_t wraps, uint32_t pos)
{
    sat_audio_status_t st;
    memset(&st, 0, sizeof(st));
    st.playing = playing;
    st.wraps = wraps;
    st.pos = pos;
    return st;
}

static void
test_lists(void)
{
    room_init(&r, both, both_size, &pak);
    CHECK(r.playing == ROOM_NONE);
    CHECK(r.game_count == 2u && r.games[0].number == 1u && r.games[1].number == 2u);
    CHECK(strcmp(r.games[0].sfx_pak, "SOR1/SFX.PAK") == 0 && strcmp(r.games[0].core_pak, "SOR1/CORE.PAK") == 0);
    CHECK(strcmp(r.games[1].sfx_pak, "SOR2J/SFX.PAK") == 0 && strcmp(r.games[1].core_pak, "SOR2J/CORE_US.PAK") == 0);
    for (r.game = 0u; r.game < 2u; r.game++) {
        for (unsigned i = 0; i < r.games[r.game].count; i++) {
            const sat_sound_track_t *const t = &r.tracks[r.games[r.game].first + i];
            printf("%s|%04X|%s|%s\n", t->name, t->request, room_title(&r, i), room_composer(room_song(&r, i)));
        }
    }
    /* Both cartridges' packs: the USA one's. */
    room_init(&r, all, all_size, &pak);
    CHECK(r.game_count == 1u && strcmp(r.games[0].sfx_pak, "SOR2/SFX.PAK") == 0);
    CHECK(strcmp(r.games[0].core_pak, "SOR2/CORE_US.PAK") == 0);
    /* A disc without SoR2's songs: SoR1 alone, and no other game to turn to. */
    room_init(&r, one, one_size, &pak);
    CHECK(r.game_count == 1u && r.games[0].number == 1u && r.games[0].sfx_pak == NULL);
    CHECK(room_step(&r, SAT_BTN_Z) == 0u && r.message != NULL && r.game == 0u);
    /* No catalogue: file names, nobody credited. */
    room_init(&r, one, one_size, NULL);
    CHECK(strcmp(room_title(&r, 0u), "S1_81") == 0);
    CHECK(strcmp(room_composer(room_song(&r, 0u)), "COMPOSER NOT KNOWN") == 0);
    /* SoR3's samples: Japan's where they are the only ones (below, the other cartridges'). */
    room_init(&r, japan, japan_size, &pak);
    CHECK(r.game_count == 1u && r.games[0].number == 3u);
    CHECK(r.games[0].sfx_pak != NULL && strcmp(r.games[0].sfx_pak, "SOR3/SFX_JP.PAK") == 0);
    CHECK(r.games[0].core_pak == NULL);
    /* Three games, cut at the songs there is room for; Z goes to the next one. */
    room_init(&r, three, three_size, NULL);
    CHECK(r.game_count == 3u && r.games[1].count == 26u && r.games[2].count == ROOM_SONGS - 43u);
    CHECK(strcmp(r.games[2].sfx_pak, "SOR3/SFX.PAK") == 0 && r.games[2].core_pak == NULL);
    for (unsigned k = 1u; k <= 3u; k++) {
        CHECK(room_step(&r, SAT_BTN_Z) == (ROOM_DO_STOP | ROOM_DO_GAME) && r.game == k % 3u);
        CHECK(strcmp(room_title(&r, 1u), k == 1u ? "S2_01" : k == 2u ? "S3_01" : "S1_82") == 0);
    }
    /* A damaged manifest lists nothing. */
    one[one_size - 30u] ^= 1u;
    room_init(&r, one, one_size, &pak);
    CHECK(r.game_count == 0u);
    room_init(&r, one, 0u, &pak);
    CHECK(r.game_count == 0u);
}

static void
test_choosing(void)
{
    start();
    CHECK(room_step(&r, 0u) == 0u && room_step(&r, SAT_BTN_UP) == 0u && r.song == 25u);
    CHECK(room_step(&r, SAT_BTN_DOWN) == 0u && r.song == 0u && r.state == ROOM_STOPPED);
    CHECK(room_step(&r, SAT_BTN_A) == ROOM_DO_PLAY && r.playing == 0u && r.state == ROOM_STARTING);
    CHECK(room_step(&r, SAT_BTN_DOWN) == 0u && r.song == 1u && r.playing == 0u); /* looking does not stop it */
    CHECK(room_step(&r, SAT_BTN_L) == ROOM_DO_PLAY && r.playing == 0u);
    CHECK(room_step(&r, SAT_BTN_L) == ROOM_DO_PLAY && r.playing == 25u);
    CHECK(room_step(&r, SAT_BTN_R) == ROOM_DO_PLAY && r.playing == 0u);
    CHECK(room_step(&r, SAT_BTN_L | SAT_BTN_R) == 0u && r.playing == 0u); /* the soft return's buttons */
    CHECK(room_step(&r, SAT_BTN_LEFT) == 0u && r.sample == 57u);
    CHECK(room_step(&r, SAT_BTN_RIGHT) == 0u && r.sample == 0u);
    CHECK(room_step(&r, SAT_BTN_X) == ROOM_DO_SAMPLE && r.playing == 0u);
    CHECK(room_step(&r, SAT_BTN_DOWN | SAT_BTN_X) == 0u && r.song == 1u); /* one thing a press */
    r.sample_count = 0u; /* SFX.PAK missing or unreadable */
    CHECK(room_step(&r, SAT_BTN_X) == 0u && r.message != NULL);
    CHECK(room_step(&r, SAT_BTN_RIGHT) == 0u && r.sample == 0u && r.message != NULL);
    CHECK(room_step(&r, 0u) == 0u && r.message != NULL); /* until the next press */
    CHECK(room_step(&r, SAT_BTN_L | SAT_BTN_R) == 0u && r.message == NULL); /* not a sample's button */
    CHECK(room_step(&r, SAT_BTN_START) == ROOM_DO_STOP && r.playing == ROOM_NONE && r.message == NULL);
    CHECK(room_step(&r, SAT_BTN_A) == ROOM_DO_PLAY);
    CHECK(room_step(&r, SAT_BTN_B) == (ROOM_DO_STOP | ROOM_DO_LEAVE) && r.playing == ROOM_NONE);
}

static void
test_modes(void)
{
    start();
    CHECK(room_step(&r, SAT_BTN_Y) == ROOM_DO_MODE && r.mode == SAT_AUDIO_SYNTHESIZED); /* nothing to play */
    CHECK(room_step(&r, SAT_BTN_Y) == ROOM_DO_MODE && r.mode == SAT_AUDIO_STREAMED);
    (void)room_step(&r, SAT_BTN_A);
    (void)room_step(&r, SAT_BTN_DOWN);
    r.loops = 3u;
    /* The song that plays goes on in the other mode, not the one looked at. */
    CHECK(room_step(&r, SAT_BTN_Y) == (ROOM_DO_MODE | ROOM_DO_PLAY));
    CHECK(r.playing == 0u && r.song == 0u && r.loops == 0u && r.state == ROOM_STARTING);
    /* Another game starts Streamed. */
    CHECK(room_step(&r, SAT_BTN_Z) == (ROOM_DO_STOP | ROOM_DO_GAME));
    CHECK(r.game == 0u && r.mode == SAT_AUDIO_STREAMED && r.playing == ROOM_NONE && r.song == 0u);
    /* SoR3 has no driver here: Y says so and changes nothing. */
    r.games[0].core_pak = NULL;
    (void)room_step(&r, SAT_BTN_A);
    CHECK(room_step(&r, SAT_BTN_Y) == 0u && r.mode == SAT_AUDIO_STREAMED && r.message != NULL && r.playing == 0u);
    /* Without the catalogue the driver's request is not known. */
    room_init(&r, both, both_size, NULL);
    (void)room_step(&r, SAT_BTN_Z);
    (void)room_step(&r, SAT_BTN_Y);
    CHECK(room_step(&r, SAT_BTN_A) == 0u && r.message != NULL && r.playing == ROOM_NONE);
    /* A Streamed song goes on: Y refuses before anything stops. */
    (void)room_step(&r, SAT_BTN_Y);
    CHECK(r.mode == SAT_AUDIO_STREAMED && room_step(&r, SAT_BTN_A) == ROOM_DO_PLAY);
    CHECK(room_step(&r, SAT_BTN_Y) == 0u && r.mode == SAT_AUDIO_STREAMED);
    CHECK(r.message != NULL && r.playing == 0u && r.state == ROOM_STARTING);
}

static void
test_error_totals(void)
{
    room_errors_t e = { 0u, 0u, 0u, 0u, 0u };
    sat_audio_status_t st = status(0u, 0u, 0u);
    st.cd_errors = 1u;
    st.starves = 5u;
    st.late = 7u;
    room_note(&e, &st, false);
    CHECK(e.cd_errors == 1u && e.starves == 5u && e.slips == 7u);
    /* Synthesized counts from 0 at Y, then on from song to song. */
    room_note(&e, &st, true);
    CHECK(e.cd_errors == 1u && e.starves == 10u && e.slips == 14u);
    st.starves = 6u;
    room_note(&e, &st, true);
    CHECK(e.starves == 11u && e.slips == 14u);
    /* Streamed again: each song its own. */
    room_note(&e, &st, false);
    st.starves = 2u;
    room_note(&e, &st, false);
    CHECK(e.cd_errors == 3u && e.starves == 19u && e.slips == 28u);
}

static void
test_streamed_clock(void)
{
    start();
    sat_audio_status_t st = status(0u, 0u, 0u);
    CHECK(!room_frame(&r, SAT_BGM_OFF, &st) && r.state == ROOM_STOPPED);
    (void)room_step(&r, SAT_BTN_A);
    room_started(&r, true);
    CHECK(!room_frame(&r, SAT_BGM_STARTING, &st) && r.state == ROOM_STARTING);
    st = status(1u, 0u, 32000u * 61u + 31999u);
    CHECK(!room_frame(&r, SAT_BGM_PLAYING, &st) && r.state == ROOM_PLAYING && r.seconds == 61u && r.loops == 0u);
    st = status(1u, 2u, 32000u * 300u);
    CHECK(!room_frame(&r, SAT_BGM_PLAYING, &st) && r.seconds == 300u && r.loops == 2u);
    st = status(2u, 0u, 32000u);
    CHECK(!room_frame(&r, SAT_BGM_PLAYING, &st) && r.state == ROOM_ENDED);
    /* A bad file, a start that fails, a CD that never answers: said, and the room goes on. */
    (void)room_step(&r, SAT_BTN_A);
    CHECK(room_frame(&r, SAT_BGM_FAILED, &st) && r.playing == ROOM_NONE && r.message != NULL);
    (void)room_step(&r, SAT_BTN_A);
    room_started(&r, false);
    CHECK(r.state == ROOM_STOPPED && r.message != NULL && !room_frame(&r, SAT_BGM_OFF, &st));
    CHECK(room_step(&r, SAT_BTN_A) == ROOM_DO_PLAY && r.message == NULL);
    unsigned waited = 1u;
    while (!room_frame(&r, SAT_BGM_STARTING, &st) && waited < 5000u) {
        waited++;
    }
    CHECK(waited == ROOM_START_LIMIT && r.state == ROOM_STOPPED && r.message != NULL);
}

static void
test_synthesized_clock(void)
{
    start();
    (void)room_step(&r, SAT_BTN_Y);
    r.song = 17u; /* S2_13: a loop of 1,792 frames */
    (void)room_step(&r, SAT_BTN_A);
    const room_song_t *const s = room_song(&r, 17u);
    CHECK(strcmp(room_title(&r, 17u), "Revenge of Mr. X") == 0 && s->loops);
    CHECK(s->loop_start == 957334u && s->loop_end == 1913067u && s->total == 1913067u); /* the header the test disc gives it */
    const uint32_t end = (s->loop_end * 3u + 1599u) / 1600u; /* the first frame at or past it */
    const uint32_t loop = (s->loop_end - s->loop_start) * 3u / 1600u;
    sat_audio_status_t st = status(0u, 0u, 0u);
    for (uint32_t f = 1u; f <= end + 2u * loop; f++) {
        CHECK(!room_frame(&r, SAT_BGM_OFF, &st) && r.state == ROOM_PLAYING);
        if (f == end - 1u || f == end || f == end + loop - 1u || f == end + loop + 1u) {
            CHECK(r.loops == (f < end ? 0u : f < end + loop ? 1u : 2u));
        }
    }
    CHECK(r.seconds == (end + 2u * loop) / 60u);
    r.song = 23u; /* S2_19: a jingle */
    (void)room_step(&r, SAT_BTN_A);
    CHECK(!room_song(&r, 23u)->loops && room_song(&r, 23u)->total > 32000u);
    const uint32_t over = room_song(&r, 23u)->total * 3u / 1600u + 2u;
    for (uint32_t f = 0u; f < over; f++) {
        (void)room_frame(&r, SAT_BGM_OFF, &st);
    }
    CHECK(r.state == ROOM_ENDED && r.loops == 0u);
}

/* Every song ends, or comes round, on the first frame at or past its point. */
static void
test_every_songs_end(void)
{
    const sat_audio_status_t st = status(0u, 0u, 0u);
    start();
    (void)room_step(&r, SAT_BTN_Y);
    for (unsigned song = 0; song < r.games[r.game].count; song++) {
        r.song = (uint8_t)song;
        (void)room_step(&r, SAT_BTN_A);
        const room_song_t *const s = room_song(&r, song);
        const uint32_t end = (uint32_t)(((uint64_t)(s->loops ? s->loop_end : s->total) * 3u + 1599u) / 1600u);
        for (uint32_t f = 1u; f <= end; f++) {
            (void)room_frame(&r, SAT_BGM_OFF, &st);
            CHECK(f < end - 1u || (f == end) == (s->loops ? r.loops == 1u : r.state == ROOM_ENDED));
        }
    }
}

static void
test_meters(void)
{
    int32_t sum[2] = { 0, 0 };
    room_mix(7u << 13 | 0x1Fu << 8, 1000, sum); /* the stream's left slot */
    CHECK(sum[0] == 1000 && sum[1] == 0);
    room_mix(7u << 13 | 0x0Fu << 8, -500, sum); /* and its right */
    CHECK(sum[0] == 1000 && sum[1] == -500);
    room_mix(0x1F00u, 30000, sum); /* not sent */
    CHECK(sum[0] == 1000 && sum[1] == -500);
    sum[0] = sum[1] = 0;
    room_mix(5u << 13, 4000, sum); /* the centre, 12 dB down */
    CHECK(sum[0] == 1000 && sum[1] == 1000);
    sum[0] = sum[1] = 0;
    room_mix((uint16_t)(7u << 13 | 0x13u << 8), 8192, sum); /* the right 9 dB down */
    CHECK(sum[0] == 8192 && sum[1] == 2896);
    sum[0] = sum[1] = 0;
    room_mix((uint16_t)(7u << 13 | 0x16u << 8), 8192, sum); /* 18 dB down */
    CHECK(sum[0] == 8192 && sum[1] == 1024);
    /* 3 dB a segment, down from full scale. */
    static const uint16_t steps[] =
        { 260u, 368u, 519u, 734u, 1036u, 1464u, 2068u, 2920u, 4125u, 5827u, 8231u, 11627u, 16423u, 23198u };
    CHECK(sizeof(steps) / sizeof(steps[0]) == ROOM_SEGMENTS && room_segments(0) == 0u);
    for (unsigned i = 0; i < ROOM_SEGMENTS; i++) {
        CHECK(room_segments(steps[i] - 1) == i && room_segments(steps[i]) == i + 1u);
    }
    CHECK(room_segments(32767) == ROOM_SEGMENTS);
}

int
main(int argc, char **argv)
{
    if (argc != 7) {
        return 2;
    }
    both_size = load(argv[1], both);
    one_size = load(argv[2], one);
    all_size = load(argv[4], all);
    three_size = load(argv[5], three);
    japan_size = load(argv[6], japan);
    CHECK(sat_spak_open(&pak, catalog, load(argv[3], catalog)) == SAT_SPAK_OK);
    test_choosing();
    test_modes();
    test_error_totals();
    test_streamed_clock();
    test_synthesized_clock();
    test_every_songs_end();
    test_meters();
    test_lists();
    printf(failures == 0 ? "jukebox_model OK\n" : "jukebox_model: %d failures\n", failures);
    return failures != 0;
}
