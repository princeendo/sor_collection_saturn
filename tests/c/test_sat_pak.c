/* sat_pak.c's listing over a disc whose sectors may fail: cdfs is not told of a failure (its walk
 * goes on with the buffer it gave), so the listing must end and say so. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_YAUL_H
typedef uint32_t sector_t;
typedef enum { CDFS_ENTRY_TYPE_FILE, CDFS_ENTRY_TYPE_DIRECTORY } cdfs_entry_type_t;
typedef struct {
    cdfs_entry_type_t type;
    char name[32];
    uint32_t size;
    sector_t starting_fad;
} cdfs_filelist_entry_t;
typedef void (*cdfs_sector_read_t)(sector_t, void *);
typedef struct {
    cdfs_filelist_entry_t *entries;
    uint32_t entries_count;
    cdfs_sector_read_t read;
} cdfs_filelist_t;
static void cdfs_filelist_init(cdfs_filelist_t *l, cdfs_filelist_entry_t *e, cdfs_sector_read_t read, uint32_t n) {
    (void)n;
    *l = (cdfs_filelist_t){ e, 0u, read };
}
static uint8_t g_low_scratch[0x10000];
#include "boot_handoff.h"
#undef SAT_LOW_SCRATCH_ADDR
#define SAT_LOW_SCRATCH_ADDR ((uintptr_t)g_low_scratch)

/* libyaul's walk (its disassembly): one static sector, the size in bytes 14 to 17 of its first
 * record, sectors until that many are read, a record of length 0 ends a sector. Here a record is
 * its length at 33, its type and one letter. */
static uint8_t g_sector[2048];
static void walk(cdfs_filelist_t *l, sector_t at) {
    uint32_t sectors = 1u;
    for (uint32_t n = 0; n < sectors; n++) {
        l->read(at + n, g_sector);
        if (n == 0u) sectors = ((uint32_t)g_sector[14] << 24 | (uint32_t)g_sector[15] << 16 | (uint32_t)g_sector[16] << 8 | g_sector[17]) / 2048u;
        assert(sectors != 0u && sectors < 9u);
        for (const uint8_t *r = g_sector + 33; *r != 0u; r += *r) {
            cdfs_filelist_entry_t *const e = &l->entries[l->entries_count++];
            memset(e, 0, sizeof *e);
            e->type = r[1] ? CDFS_ENTRY_TYPE_DIRECTORY : CDFS_ENTRY_TYPE_FILE;
            e->name[0] = (char)r[2];
            e->size = 100u;
            e->starting_fad = r[3];
        }
    }
}
static void cdfs_filelist_root_read(cdfs_filelist_t *l) { walk(l, 18u); }
static void cdfs_filelist_read(cdfs_filelist_t *l, const cdfs_filelist_entry_t dir) { walk(l, dir.starting_fad); }
#include "../../src/common/sat_pak.c"

static unsigned g_fail_at, g_reads; /* the sector that fails */
void sat_cd_reset(void) {}
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst) {
    uint8_t *const s = dst;
    (void)sectors;
    g_reads++;
    if (fad - 150u == g_fail_at) return false;
    memset(s, 0, 2048u);
    s[16] = 8u;
    static const uint8_t k_root[] = { 4, 0, 'M', 99, 4, 1, 'D', 20, 4, 1, 'E', 21 };
    if (fad == 168u) memcpy(s + 33, k_root, sizeof k_root);
    else s[33] = 4u, s[35] = (uint8_t)('0' + fad - 170u), s[36] = 50u;
    return true;
}

int main(void) {
    sat_pak_loc_t loc;
    assert(sat_pak_init() && g_reads == 3u);
    assert(sat_pak_find("M", &loc) && loc.fad == 99u && sat_pak_find("D/0", &loc) && sat_pak_find("E/1", &loc) && !sat_pak_find("D/M", &loc));
    for (g_fail_at = 18u; g_fail_at <= 21u; g_fail_at++) {
        if (g_fail_at == 19u) continue;
        g_reads = 0u;
        assert(!sat_pak_init() && !sat_pak_find("M", &loc) && g_reads == (g_fail_at == 18u ? 1u : g_fail_at - 18u));
    }
    puts("sat_pak: ok");
    return 0;
}
