/*
 * SoR1's packs (M3.3-load): all four are read once at boot and stay (D-139). After
 * sor1_sat_load_done only the music may read the disc: sat_cd.c reports each play here,
 * a directory's too, and every other one is counted.
 *
 * No Yaul here: tests/c/test_sor1_sat_load.c runs it against stubs.
 */
#include "sor1_sat.h"

#include <string.h>

#include "sat_audio.h"
#include "sat_loading_bar.h"
#include "sat_pak.h"
#include "sor1_game.h"

void sat_loading_take(uint32_t bytes); /* sat_loading.h, which has Yaul */
void sat_loading_read(uint32_t bytes);

static const char *const k_name[SOR1_PACKS] = { "SOR1/CORE.PAK", "SOR1/PLAYERS.PAK", "SOR1/ART.PAK", "SOR1/SFX.PAK" };
static sor1_sat_load_t s_load;
static bool s_booted;
static uint32_t s_music_from, s_music_to; /* the songs' sectors: all of /AUDIO/S1_* */

static bool fault(unsigned pack, sor1_pack_fault_t why, uint32_t size, uint32_t room) {
    s_load.fault = why;
    s_load.name = k_name[pack];
    s_load.pack = pack;
    s_load.size = size;
    s_load.room = room;
    return false;
}

static bool found(unsigned pack, uint32_t room, sat_pak_loc_t *loc) {
    if (!sat_pak_find(k_name[pack], loc)) return fault(pack, SOR1_PACK_MISSING, 0u, room);
    if (sat_pak_sector_round(loc->size) > room) return fault(pack, SOR1_PACK_TOO_LARGE, loc->size, room);
    return true;
}

static void read_done(uint32_t size) {
    s_load.packs++;
    s_load.bytes += size;
}

bool sor1_sat_load(uint8_t *const at[SOR1_PACK_SFX], const uint32_t room[SOR1_PACK_SFX]) {
    sat_pak_loc_t loc;
    memset(&s_load, 0, sizeof s_load);
    s_booted = false;
    s_music_from = s_music_to = 0u;
    if (!sat_pak_init()) {
        (void)fault(SOR1_PACK_CORE, SOR1_PACK_UNREAD, 0u, 0u);
        s_load.name = "SOR1"; /* no listing, so not one pack's fault */
        return false;
    }
    uint32_t all = 0u;
    for (unsigned p = 0; p < SOR1_PACKS; p++) {
        if (sat_pak_find(k_name[p], &loc)) all += p == SOR1_PACK_SFX ? SAT_BAR_BANK(loc.size) : loc.size;
    }
    sat_loading_take(all);
    for (unsigned p = 0; p < SOR1_PACK_SFX; p++) {
        if (!found(p, room[p], &loc)) return false;
        sat_loading_read(loc.size);
        if (!sat_pak_read(loc.fad, loc.size, at[p])) return fault(p, SOR1_PACK_UNREAD, loc.size, room[p]);
        sor1_sat_load_sync();
        if ((p == SOR1_PACK_CORE ? sor1_open_core : sor1_open_pack)(at[p], loc.size) != SAT_SPAK_OK) {
            return fault(p, SOR1_PACK_DAMAGED, loc.size, room[p]);
        }
        read_done(loc.size);
    }
    /* The samples go to Sound RAM: a sector of header, then the bank. */
    enum { SFX_ROOM = 2048 + SAT_AUDIO_SFX_BANK_END - SAT_AUDIO_SFX_BANK };
    sat_audio_mode_report_t mode;
    if (!found(SOR1_PACK_SFX, SFX_ROOM, &loc)) return false;
    sat_loading_read(SAT_BAR_BANK(loc.size));
    const bool table = sat_audio_init(k_name[SOR1_PACK_SFX]);
    if (table) (void)sat_audio_set_mode(SAT_AUDIO_STREAMED, &mode);
    if (!table || mode.bank_bytes == 0u || mode.bank_crc != mode.pak_crc) {
        return fault(SOR1_PACK_SFX, SOR1_PACK_DAMAGED, loc.size, SFX_ROOM);
    }
    s_load.sound_tries = mode.tries;
    read_done(loc.size);
    return true;
}

void sor1_sat_load_done(void) {
    for (uint32_t song = SOR1_FIRST_SONG; song <= SOR1_LAST_SONG; song++) {
        sat_pak_loc_t loc;
        if (!sat_pak_find(sor1_sat_song_path((uint8_t)song), &loc)) continue;
        const uint32_t end = loc.fad + sat_pak_sector_round(loc.size) / 2048u;
        if (s_music_to == 0u || loc.fad < s_music_from) s_music_from = loc.fad;
        if (end > s_music_to) s_music_to = end;
    }
    s_booted = true;
}

const sor1_sat_load_t *sor1_sat_load_stats(void) { return &s_load; }

void sor1_sat_load_note_read(uint32_t fad) {
    if (!s_booted) {
        s_load.reads_at_boot++;
    } else if (fad < s_music_from || fad >= s_music_to) {
        s_load.reads_after_boot++;
    }
}
