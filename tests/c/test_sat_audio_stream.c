/* The streamed music (sat_audio.c) over a drive that refuses a play, falls silent or stops short:
 * the sound CPU's side is a model that reads the FIFO at its rate and checks that every byte is the
 * song's next one, whatever the drive did, and counts the frames in which there was none. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <yaul.h>

static void bus_write(uint32_t at, uint16_t value, unsigned size);
static uint16_t bus_read(uint32_t at);
#undef MEMORY_READ
#define MEMORY_READ(size, at)     bus_read((uint32_t)(at))
#define MEMORY_WRITE(size, at, v) bus_write((uint32_t)(at), (uint16_t)(v), (size))

#include "sat_audio.h"
#include "boot_handoff.h"
static uint8_t g_scratch[17u * 2048u], g_ring[64u * 2048u];
#undef SAT_LOW_SCRATCH_ADDR
#define SAT_LOW_SCRATCH_ADDR ((uintptr_t)g_scratch)
#undef SAT_LOW_STREAM_ADDR
#define SAT_LOW_STREAM_ADDR ((uintptr_t)g_ring)
#include "../../src/common/sat_audio.c"

enum {
    FRAME = 3507, SONG = 5000, PACK = 900000, SEEK = 20, /* FRT/128 ticks; the files' places; frames */
    TOTAL = 700000, LOOP_START = 100000, HEAD = 31072, /* so that the rejoin is a sector's first byte */
    DRAIN = 534, BUFFERS = 64 * 2048 + 65534,
};
_Static_assert((LOOP_START + HEAD) % 2048 == 0, "the rejoin");

uint16_t sat_hw_frt(void) { static uint16_t t; return t += 50u; }
uint32_t sat_hw_sound_start_with(sat_hw_sound_loader_t load, void *ctx) { (void)load, (void)ctx; return 1u; }
void sat_hw_sound_load_program(const uint8_t *prog, size_t size) { (void)prog, (void)size; }
bool sat_pak_find(const char *name, sat_pak_loc_t *loc) {
    (void)name;
    loc->fad = SONG;
    loc->size = 17u * 2048u + TOTAL;
    return true;
}
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst) { (void)fad, (void)size, (void)dst; return true; }

static uint8_t body(uint32_t at) { return (uint8_t)(at * 40503u >> 9); }
static uint8_t g_song[17u * 2048u]; /* the header and the loop head */

/* --- the drive --- */

static struct {
    uint32_t at, end;
    unsigned seek, since;            /* frames to the first sector; ticks since the last one */
    bool dead;                       /* this play brings nothing more */
    unsigned plays, songs, resets, other;
    unsigned refuse, silent, brief;  /* the next plays refused; that bring nothing; cut off */
    unsigned stop_at;                /* the play now falls silent before this place */
    sat_cd_faults_t f;
} g_cd;

const sat_cd_faults_t *sat_cd_faults(void) { return &g_cd.f; }
bool sat_cd_play(uint32_t fad, uint32_t sectors) {
    const bool song = fad < PACK;
    g_cd.plays++;
    g_cd.songs += song;
    /* never over a play of the song that still brings its sectors */
    assert(!song || g_cd.dead || g_cd.at == g_cd.end || g_cd.at >= PACK);
    g_cd.dead = true;
    if (g_cd.refuse != 0u) return g_cd.refuse--, false;
    g_cd.at = fad;
    g_cd.end = fad + sectors;
    g_cd.seek = SEEK;
    g_cd.since = 0u;
    g_cd.dead = g_cd.silent != 0u;
    g_cd.silent -= g_cd.silent != 0u;
    g_cd.stop_at = 0u;
    if (g_cd.brief != 0u) g_cd.brief--, g_cd.stop_at = fad + 5u;
    return true;
}
bool sat_cd_play_brief(uint32_t fad, uint32_t sectors) { return sat_cd_play(fad, sectors); }
int sat_cd_take(void *dst, uint32_t silent) {
    if (g_cd.at == g_cd.stop_at) g_cd.dead = true;
    if (g_cd.dead || g_cd.seek != 0u || g_cd.at == g_cd.end) {
        g_cd.since += FRAME;
        if (g_cd.since <= silent) return 0;
        g_cd.since = 0u;
        g_cd.f.first = (sat_cd_fault_t){ SAT_CD_SILENT, true, 0x0100u, 0x0041u, g_cd.at };
        g_cd.f.faults++;
        return -1;
    }
    uint8_t *const to = dst;
    const uint32_t sector = g_cd.at++ - SONG;
    for (uint32_t i = 0; i < 2048u; i++) to[i] = sector < 17u ? g_song[sector * 2048u + i] : body((sector - 17u) * 2048u + i);
    g_cd.since = 0u;
    return 1;
}
void sat_cd_again(bool other_way) { g_cd.resets++, g_cd.other += other_way; }
void sat_cd_stop(void) { g_cd.dead = true; }
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst) { (void)fad, (void)sectors, (void)dst; return true; }

/* --- the sound CPU --- */

static uint16_t g_sound[0x40000];
static uint32_t g_next, g_wraps, g_empty; /* the byte that it reads next; frames without a byte */
static bool g_cpu_on = true;
#define MB(off) g_sound[(SAT_AUDIO_DRV_MAILBOX + (off)) / 2u]

static uint16_t bus_read(uint32_t at) { return at >= SOUND_RAM && at < SOUND_RAM + 0x80000u ? g_sound[(at - SOUND_RAM) / 2u] : 0u; }
static void bus_write(uint32_t at, uint16_t value, unsigned size) {
    if (at < SOUND_RAM || at >= SOUND_RAM + 0x80000u) return;
    uint16_t *const w = &g_sound[(at - SOUND_RAM) / 2u];
    *w = size == 16u ? value : at % 2u != 0u ? (uint16_t)((*w & 0xFF00u) | (value & 0xFFu)) : (uint16_t)((*w & 0xFFu) | value << 8);
    if (at != SOUND_RAM + SAT_AUDIO_DRV_MAILBOX + MB_CMD_SEQ) return;
    MB(MB_ACK_SEQ) = value;
    const uint16_t cmd = MB(MB_CMD);
    MB(MB_PLAYING) = cmd == CMD_STOP ? 0u : cmd == CMD_PAUSE ? 3u : 1u;
    if (cmd == CMD_PLAY) g_next = g_wraps = 0u, MB(MB_STARVES) = 0u;
}

static void frame(void) {
    static unsigned head; /* bytes of the loop head left: resident, nothing is read */
    if (g_cd.seek != 0u) g_cd.seek--;
    sat_audio_update();
    MB(MB_TICKS) = (uint16_t)(MB(MB_TICKS) + (g_cpu_on ? 3u : 0u));
    if (MB(MB_PLAYING) != 1u) return;
    if (g_next == 0u) head = 0u;
    if (head != 0u) {
        head -= head < DRAIN ? head : DRAIN;
        return;
    }
    const uint16_t had = (uint16_t)(MB(MB_FIFO_W) - MB(MB_FIFO_R));
    MB(MB_STARVES) = (uint16_t)(MB(MB_STARVES) + (had == 0u && g_empty == 0u));
    g_empty = had == 0u ? g_empty + 1u : 0u;
    for (unsigned n = 0; n < DRAIN && n < had && head == 0u; n++) {
        const uint16_t r = MB(MB_FIFO_R)++;
        const uint16_t w = g_sound[(SAT_AUDIO_FIFO + r) / 2u];
        assert((uint8_t)(r % 2u != 0u ? w : w >> 8) == body(g_next));
        if (++g_next == TOTAL) g_next = LOOP_START + HEAD, g_wraps++, head = HEAD;
    }
}

static unsigned g_starved; /* frames of silence in the last run */
static void run(unsigned frames) {
    g_starved = 0u;
    while (frames-- != 0u) {
        frame();
        g_starved += g_empty != 0u;
    }
}

static void begin(void) {
    sat_audio_bgm_stop();
    sat_audio_pak_cancel();
    memset(&g_cd, 0, sizeof g_cd);
    memset(&s_faults, 0, sizeof s_faults);
    g_cd.dead = true;
    g_empty = 0u;
    assert(sat_audio_bgm_start("AUDIO/X.ADP") && sat_audio_bgm_state() == SAT_BGM_STARTING);
}

static void playing(void) { /* and every buffer full */
    begin();
    run(400u);
    assert(sat_audio_bgm_state() == SAT_BGM_PLAYING && g_starved == 0u && g_cd.songs == 1u);
    assert(s_bgm.count * 2048u + s_fill > BUFFERS - 4096u && sat_audio_fault_line() == NULL);
}

static void put32(uint32_t at, uint32_t v) { for (unsigned i = 0; i < 4u; i++) g_song[at + i] = (uint8_t)(v >> (24u - 8u * i)); }

int main(void) {
    static uint8_t pack[60u * 2048u];
    put32(0u, 0x53414450u);
    put32(4u, 1u << 16 | ADP_FLAG_LOOP);
    put32(12u, TOTAL);
    put32(16u, LOOP_START);
    put32(20u, TOTAL);
    put32(24u, HEAD);
    put32(28u, 17u + (LOOP_START + HEAD) / 2048u);
    put32(48u, 0x8800u);
    for (uint32_t i = 0; i < HEAD; i++) g_song[2048u + i] = body(LOOP_START + i);
    put32(52u, sat_crc32(g_song + 2048u, HEAD));
    put32(60u, sat_crc32(g_song, 60u));
    s_mode = SAT_AUDIO_STREAMED;
    const unsigned lap = (TOTAL - LOOP_START) / DRAIN + 2u;

    playing(); /* nothing wrong: a play a pass */
    run(3u * lap);
    assert(g_starved == 0u && g_wraps == 3u && g_cd.songs == 4u && g_cd.resets == 0u && s_bgm.st.cd_errors == 0u && s_faults.restarts == 0u);

    playing(); /* the play at the rejoin refused, once and four times: 2 seconds, and the buffers hold 6 */
    for (unsigned n = 1; n <= 4u; n += 3u) {
        g_cd.refuse = n;
        const unsigned songs = g_cd.songs;
        run(lap);
        assert(g_cd.refuse == 0u && g_starved == 0u && g_cd.songs == songs + n + 1u);
    }
    assert(s_faults.restarts == 5u && g_cd.resets == 5u && g_cd.other == 2u && s_bgm.faults == 0u);

    playing(); /* silent in mid-song, with the CD's own buffer empty: no gap */
    g_cd.stop_at = g_cd.at + 30u;
    run(400u);
    assert(g_starved == 0u && g_cd.songs == 2u && g_cd.f.faults == 1u);
    assert(strcmp(sat_audio_fault_line(), "R1 S0 8N 0100 0041") == 0);
    run(2u * lap);
    assert(g_starved == 0u);

    playing(); /* and the next plays silent as well: silence, then the very next byte (the model checks it) */
    g_cd.stop_at = g_cd.at;
    g_cd.silent = 2u;
    run(900u);
    assert(g_starved > 60u && g_empty == 0u && g_cd.songs == 4u && s_faults.starves == 1u && s_faults.restarts == 3u);
    assert(strncmp(sat_audio_fault_line(), "R3 S1 ", 6u) == 0);
    run(2u * lap);
    assert(g_starved == 0u && g_cd.resets == 3u);

    playing(); /* a play that ends short, at the rejoin */
    g_cd.brief = 1u;
    run(2u * lap);
    assert(g_cd.brief == 0u && g_starved == 0u && s_faults.restarts == 1u);

    playing(); /* refused after a pack: the music had 2 seconds left */
    assert(sat_audio_pak_request(PACK, sizeof pack, pack));
    while (!s_pak.started) frame();
    g_cd.refuse = 1u;
    run(600u);
    assert(sat_audio_pak_status() == 0 && g_starved == 0u && s_faults.restarts == 1u);
    /* a pack takes the CD while a try is due: the play after the pack is that try */
    s_bgm.again = 20u;
    g_cd.dead = true;
    const unsigned before = g_cd.songs;
    (void)sat_audio_pak_read(PACK, 4u * 2048u, pack);
    assert(s_bgm.again == 0u);
    run(200u);
    assert(g_cd.songs == before + 1u && g_starved == 0u);

    playing(); /* while a pack has the CD, however long, the music asks for nothing */
    assert(sat_audio_pak_request(PACK, sizeof pack, pack));
    while (!s_pak.started) frame();
    const unsigned songs = g_cd.songs;
    g_cd.dead = true;
    while (s_pak.started) {
        assert(g_cd.songs == songs && g_cd.resets == 0u);
        frame();
    }
    sat_audio_pak_cancel();
    run(200u);
    assert(g_cd.songs == songs + 1u && g_starved == 0u);

    playing(); /* silent into a pause: the buffers fill meanwhile, and the song goes on from where it was */
    g_cd.stop_at = g_cd.at;
    run(60u);
    assert(s_bgm.count < RING_SECTORS - 10u);
    sat_audio_bgm_pause(true);
    run(300u);
    assert(MB(MB_PLAYING) == 3u && s_bgm.count == RING_SECTORS && s_faults.restarts == 1u);
    sat_audio_bgm_pause(false);
    run(2u * lap);
    assert(g_wraps == 2u && g_starved == 0u && s_faults.restarts == 1u);

    for (unsigned at = 0; at < 4u; at++) { /* while a song starts: the play refused; silent in the head; in the body; short */
        begin();
        if (at == 0u) {
            sat_audio_bgm_stop();
            g_cd.refuse = 3u;
            assert(sat_audio_bgm_start("AUDIO/X.ADP"));
        }
        if (at == 1u) g_cd.stop_at = SONG + 5u;
        if (at == 2u) g_cd.stop_at = SONG + 18u;
        if (at == 3u) g_cd.stop_at = SONG + 17u;
        run(400u);
        assert(sat_audio_bgm_state() == SAT_BGM_PLAYING && g_starved == 0u && s_faults.restarts == (at == 0u ? 3u : 1u));
    }

    playing(); /* a song stopped, faded or changed while a try is due: no play for the old one */
    g_cd.stop_at = g_cd.at;
    while (s_bgm.again == 0u) frame();
    sat_audio_bgm_stop();
    run(600u);
    assert(g_cd.songs == 1u && g_cd.resets == 0u);
    assert(sat_audio_bgm_start("AUDIO/X.ADP") && s_bgm.faults == 0u && s_bgm.again == 0u);
    run(400u);
    assert(g_cd.songs == 2u && sat_audio_bgm_state() == SAT_BGM_PLAYING);

    playing(); /* the sound CPU stands still */
    g_cpu_on = false;
    run(25u);
    assert(sat_audio_fault_line() == NULL);
    run(10u);
    assert(strcmp(sat_audio_fault_line(), "SOUND CPU STOPPED") == 0);
    g_cpu_on = true;

    s_faults.cpu = false; /* the longest line: 20 characters, the pause menu's box */
    s_faults.restarts = s_faults.starves = 1000u;
    g_cd.f.faults = 1u;
    g_cd.f.first = (sat_cd_fault_t){ SAT_CD_RESET, true, 0xFF00u, 0xFFFFu, 0u };
    assert(strcmp(sat_audio_fault_line(), "R99 S99 9N FF00 FFFF") == 0);
    puts("sat_audio stream: ok");
    return 0;
}
