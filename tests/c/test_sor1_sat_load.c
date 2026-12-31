/* sor1_sat_load.c against a disc in memory (M3.3-load): the four packs load; each of them
 * missing, too large, unreadable or damaged is named; and after boot every read of the disc
 * but the music's is counted. */
#include <assert.h>
#include <stdio.h>

#include "../../src/sor1/saturn/sor1_sat_load.c"
#include "sat_crc32.h"

enum { PACK = 100, SONG_FAD = 5000, SONG_SECTORS = 40 }; /* a pack's bytes: header, one entry, data */
static uint8_t g_disc[SOR1_PACKS][PACK];
static uint32_t g_size[SOR1_PACKS];
static unsigned g_unread;
static bool g_missing[SOR1_PACKS], g_table = true, g_listed = true;
static sat_audio_mode_report_t g_mode;

static void put(uint8_t *p, uint32_t v) {
    for (unsigned i = 0; i < 4u; i++) p[i] = (uint8_t)(v >> (24u - 8u * i));
}

static void make(void) {
    for (unsigned k = 0; k < SOR1_PACKS; k++) {
        uint8_t *const p = g_disc[k];
        memset(p, 0, PACK);
        memcpy(p, "SPAK", 4u);
        p[5] = 1u;
        p[9] = 1u;
        put(p + 12, 48u);
        put(p + 16, PACK - 48u);
        for (unsigned i = 48u; i < PACK; i++) p[i] = (uint8_t)(i * 7u + k);
        put(p + 20, sat_crc32(p + 48, PACK - 48u));
        put(p + 32, 0x1000u * (k + 1u));
        put(p + 36, PACK - 48u);
        put(p + 44, PACK - 48u);
        put(p + 24, sat_crc32_update(sat_crc32(p, 24u), p + 32, 16u));
        g_size[k] = PACK;
        g_missing[k] = false;
    }
    g_unread = SOR1_PACKS;
    g_table = true;
    g_mode = (sat_audio_mode_report_t){ 1u, 0x1234u, 0x1234u, 100u };
}

bool sat_pak_init(void) {
    if (!g_listed) return false;
    static const char *const k_file[] = { "CORE.PAK", "PLAYERS.PAK", "ART.PAK", "SFX.PAK" };
    sat_pak_file_t files[SOR1_PACKS], song = { "S1_84.ADP", SONG_FAD, SONG_SECTORS * 2048u };
    uint32_t n = 0;
    for (unsigned k = 0; k < SOR1_PACKS; k++) {
        if (g_missing[k]) continue;
        memset(&files[n], 0, sizeof files[n]);
        strcpy(files[n].name, k_file[k]);
        files[n].fad = 100u * k;
        files[n++].size = g_size[k];
    }
    sat_pak_table_reset();
    return sat_pak_table_add("SOR1", files, n) && sat_pak_table_add("AUDIO", &song, 1u);
}
bool sat_pak_find(const char *name, sat_pak_loc_t *loc) { return sat_pak_table_find(name, loc); }
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst) {
    assert(size <= PACK);
    memcpy(dst, g_disc[fad / 100u], size);
    return fad / 100u != g_unread;
}
bool sat_audio_init(const char *path) { return strcmp(path, "SOR1/SFX.PAK") == 0 && g_table; }
bool sat_audio_set_mode(sat_audio_mode_t mode, sat_audio_mode_report_t *report) {
    *report = g_mode;
    return mode == SAT_AUDIO_STREAMED;
}
void sor1_sat_load_sync(void) {}
static uint32_t g_bar_all, g_bar_read; /* the loading screen's: what will be read, and what was */
void sat_loading_take(uint32_t bytes) { g_bar_all = bytes, g_bar_read = 0u; }
void sat_loading_read(uint32_t bytes) { g_bar_read += bytes; }
const char *sor1_sat_song_path(uint8_t song) { return song == 0x84u ? "AUDIO/S1_84.ADP" : "AUDIO/S1_xx.ADP"; }
const uint8_t *sor1_fault(uint32_t addr, uint32_t len) {
    (void)addr;
    (void)len;
    return 0;
}

static uint8_t g_at[SOR1_PACK_SFX][2048];
static bool load(void) {
    uint8_t *const at[] = { g_at[0], g_at[1], g_at[2] };
    static const uint32_t k_room[] = { 2048u, 2048u, 2048u };
    return sor1_sat_load(at, k_room);
}

static void refused(unsigned pack, sor1_pack_fault_t why) {
    static const char *const k_path[] = { "SOR1/CORE.PAK", "SOR1/PLAYERS.PAK", "SOR1/ART.PAK", "SOR1/SFX.PAK" };
    assert(!load());
    const sor1_sat_load_t *const l = sor1_sat_load_stats();
    assert(l->fault == why && l->pack == pack && strcmp(l->name, k_path[pack]) == 0);
    make();
}

int main(void) {
    make();
    assert(load() && sor1_sat_load_stats()->packs == SOR1_PACKS && sor1_sat_load_stats()->fault == SOR1_PACK_GOOD);
    assert(g_bar_all == (SOR1_PACKS - 1u) * PACK + SAT_BAR_BANK(PACK) && g_bar_read == g_bar_all);
    assert(sor1_data(0x1000u, 4u) == g_at[0] + 48 && sor1_data(0x2000u, 4u) == g_at[1] + 48);
    for (unsigned k = 0; k < SOR1_PACKS; k++) {
        g_missing[k] = true;
        refused(k, SOR1_PACK_MISSING);
        g_size[k] = k == SOR1_PACK_SFX ? 2048u + 0x58000u + 1u : 2049u;
        refused(k, SOR1_PACK_TOO_LARGE);
        if (k == SOR1_PACK_SFX) continue;
        g_unread = k;
        refused(k, SOR1_PACK_UNREAD);
        g_disc[k][PACK - 1u] ^= 1u; /* data */
        refused(k, SOR1_PACK_DAMAGED);
        g_disc[k][40] ^= 1u; /* index */
        refused(k, SOR1_PACK_DAMAGED);
    }
    g_listed = false;
    assert(!load() && sor1_sat_load_stats()->fault == SOR1_PACK_UNREAD && strcmp(sor1_sat_load_stats()->name, "SOR1") == 0);
    g_listed = true;
    g_table = false;
    refused(SOR1_PACK_SFX, SOR1_PACK_DAMAGED);
    g_mode.bank_bytes = 0u;
    refused(SOR1_PACK_SFX, SOR1_PACK_DAMAGED);
    g_mode.bank_crc ^= 1u;
    refused(SOR1_PACK_SFX, SOR1_PACK_DAMAGED);

    assert(load());
    sor1_sat_load_note_read(100u); /* still booting */
    sor1_sat_load_done();
    sor1_sat_load_note_read(SONG_FAD);
    sor1_sat_load_note_read(SONG_FAD + SONG_SECTORS - 1u);
    assert(sor1_sat_load_stats()->reads_at_boot == 1u && sor1_sat_load_stats()->reads_after_boot == 0u);
    sor1_sat_load_note_read(SONG_FAD - 1u);
    sor1_sat_load_note_read(SONG_FAD + SONG_SECTORS);
    sor1_sat_load_note_read(0u);
    assert(sor1_sat_load_stats()->reads_at_boot == 1u && sor1_sat_load_stats()->reads_after_boot == 3u);
    puts("sor1_sat_load: ok");
    return 0;
}
