/* sat_pak.c's listing of a synthetic ISO 9660 disc, through a model of libyaul's own walk: records
 * that end at and near a sector's end (D-164), and sectors that fail (cdfs is not told, so the
 * listing must end and say so). */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_YAUL_H
typedef uint32_t sector_t;
typedef enum { CDFS_ENTRY_TYPE_FILE = 1, CDFS_ENTRY_TYPE_DIRECTORY } cdfs_entry_type_t;
typedef struct {
    cdfs_entry_type_t type;
    char name[32];
    uint32_t size;
    sector_t starting_fad;
} cdfs_filelist_entry_t;
typedef void (*cdfs_sector_read_t)(sector_t, void *);
typedef struct {
    cdfs_filelist_entry_t *entries;
    uint32_t entries_count, room;
    cdfs_sector_read_t read;
} cdfs_filelist_t;
static void cdfs_filelist_init(cdfs_filelist_t *l, cdfs_filelist_entry_t *e, cdfs_sector_read_t read, uint32_t n) {
    *l = (cdfs_filelist_t){ e, 0u, n, read };
}
static uint8_t g_low_scratch[0x10000] __attribute__((aligned(8)));
#include "boot_handoff.h"
#undef SAT_LOW_SCRATCH_ADDR
#define SAT_LOW_SCRATCH_ADDR ((uintptr_t)g_low_scratch)

static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

/* _dirent_walk of the pinned image's cdfs.o, step for step: a record is taken only when its offset
 * and length together are at most 2,047, else the next sector is read; the count of sectors comes
 * from a sector whose first record is "."; a file's name loses ";1", and a dot before it. */
static void walk(cdfs_filelist_t *l, sector_t sector) {
    static uint8_t buf[2048];
    uint32_t sectors = 0x7FFFFFFFu, at = 0u;
    for (bool first = true;; first = false) {
        uint32_t len = 0u;
        if (!first) {
            assert(at < sizeof buf);
            len = buf[at];
        }
        if (len == 0u || at + len > 2047u) {
            if (--sectors == 0u) return;
            l->read(sector++, buf);
            if (buf[33] == 0u) sectors = (rd32(buf + 14) + 2047u) >> 11;
            assert(sectors != 0u);
            at = 0u;
            len = buf[0];
        }
        const uint8_t *const r = buf + at;
        if (r[32] > 1u) { /* it takes a name of one letter for "." or ".." */
            cdfs_filelist_entry_t e = { r[25] & 2u ? CDFS_ENTRY_TYPE_DIRECTORY : CDFS_ENTRY_TYPE_FILE, "", rd32(r + 14), rd32(r + 6) + 150u };
            uint32_t n = r[32];
            if (e.type == CDFS_ENTRY_TYPE_FILE && (n -= 2u) != 0u && r[33u + n - 1u] == '.') n--;
            memcpy(e.name, r + 33, n);
            if (l->entries_count < l->room) l->entries[l->entries_count++] = e;
        }
        at += len;
    }
}
static void cdfs_filelist_root_read(cdfs_filelist_t *l) {
    static uint8_t pvd[2048];
    l->read(16u, pvd);
    walk(l, rd32(pvd + 156 + 6));
}
static void cdfs_filelist_read(cdfs_filelist_t *l, const cdfs_filelist_entry_t dir) { walk(l, dir.starting_fad - 150u); }
#include "../../src/common/sat_pak.c"

/* The disc: the volume descriptor at 16, the root from 18, the folders from 24 and 32. */
enum { ROOT = 18, D = 24, E = 32, SECTORS = 40 };
static uint8_t g_disc[SECTORS][2048];
static uint32_t g_at, g_first; /* where the next record goes, and its folder's first sector */
static uint32_t g_last[SECTORS]; /* the record that ends on the sector's end; 0: none */
static unsigned g_fail_at, g_reads; /* the sector that fails */
void sat_cd_reset(void) {}
bool sat_cd_read(uint32_t fad, uint32_t sectors, void *dst) {
    const uint32_t sector = fad - 150u;
    assert(sectors == 1u && sector < SECTORS);
    g_reads++;
    if (sector == g_fail_at) return false;
    memcpy(dst, g_disc[sector], 2048u);
    return true;
}

static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24), p[1] = (uint8_t)(v >> 16), p[2] = (uint8_t)(v >> 8), p[3] = (uint8_t)v;
}
/* A record (ISO 9660: an even length, and never across a sector's end). */
static void put(const char *id, uint32_t n, bool dir, uint32_t sector, uint32_t size) {
    const uint32_t len = (33u + n + 1u) & ~1u;
    if (g_at % 2048u + len > 2048u) g_at = (g_at + 2047u) & ~2047u;
    uint8_t *const r = (uint8_t *)g_disc + g_at;
    r[0] = (uint8_t)len;
    wr32(r + 6, sector);
    wr32(r + 14, size);
    r[25] = dir ? 2u : 0u;
    r[32] = (uint8_t)n;
    memcpy(r + 33, id, n);
    g_at += len;
    if (g_at % 2048u == 0u) g_last[g_at / 2048u - 1u] = 2048u - len;
}
static void open_dir(uint32_t sector) {
    g_first = sector;
    g_at = sector * 2048u;
    put("\0", 1u, true, sector, 0u);
    put("\1", 1u, true, ROOT, 0u);
}
/* The folder's size: whole sectors. */
static uint32_t close_dir(void) {
    const uint32_t sectors = (g_at + 2047u) / 2048u - g_first;
    wr32(&g_disc[g_first][14], sectors * 2048u);
    return sectors;
}
/* `count` files with names of `chars` characters (a record of 35 + chars, or 36 if chars is even), numbered from g_n. */
static uint32_t g_n;
static void files(uint32_t count, int chars) {
    for (uint32_t i = 0; i < count; i++, g_n++) {
        char id[16];
        snprintf(id, sizeof id, "%0*u;1", chars, (unsigned)g_n);
        put(id, (uint32_t)chars + 2u, false, 1000u + g_n, 7u + g_n);
    }
}
static void start_disc(void) {
    memset(g_disc, 0, sizeof g_disc);
    memset(g_last, 0, sizeof g_last);
    memset(g_disc[16], 0x20, 2048u); /* text that a walk over records takes for lengths */
    wr32(&g_disc[16][156 + 6], ROOT);
    g_fail_at = 0u;
    g_reads = g_n = 0u;
}
static bool have(const char *dir, uint32_t i, int chars) {
    char path[32];
    sat_pak_loc_t loc;
    snprintf(path, sizeof path, "%s%0*u", dir, chars, (unsigned)i);
    return sat_pak_find(path, &loc) && loc.fad == 1150u + i && loc.size == 7u + i;
}

/* Yaul gets every directory sector byte for byte, but for the length of a record on its end. */
static void check_handed_over(void) {
    for (uint32_t s = ROOT; s < SECTORS; s++) {
        uint8_t want[2048], got[2048];
        memcpy(want, g_disc[s], sizeof want);
        if (g_last[s] != 0u) want[g_last[s]]--;
        list_sector_read(s, got);
        assert(memcmp(got, want, sizeof want) == 0);
    }
}

/* A disc whose folder DD has `a` files with 9 characters (44 B, as a song), `b` with 5 (40 B) and
 * `c` with 7 (42 B); the last record must end `end` bytes into a sector. */
static void folder(uint32_t a, uint32_t b, uint32_t c, uint32_t sectors, uint32_t end) {
    start_disc();
    open_dir(ROOT);
    put("DD", 2u, true, D, 0u);
    put("M.BIN;1", 7u, false, 99u, 1u);
    put("FOO.;1", 6u, false, 98u, 1u);
    assert(close_dir() == 1u);
    open_dir(D);
    files(a, 9), files(b, 5), files(c, 7);
    assert(close_dir() == sectors && (g_at - 1u) % 2048u + 1u == end);
    assert(sat_pak_init());
    assert(g_reads == 2u + sectors); /* the volume descriptor, the root, the folder: no more, no less */
    sat_pak_loc_t loc;
    assert(sat_pak_find("M.BIN", &loc) && loc.fad == 249u);
    assert(sat_pak_find("FOO", &loc) && loc.fad == 248u && !sat_pak_find("FOO.", &loc));
    for (uint32_t i = 0; i < g_n; i++) {
        if (!have("DD/", i, i < a ? 9 : i < a + b ? 5 : 7)) {
            printf("%u, %u and %u files: number %u is lost\n", (unsigned)a, (unsigned)b, (unsigned)c, (unsigned)i);
            assert(false);
        }
    }
    check_handed_over();
}

static void test_places(void) {
    folder(0u, 0u, 0u, 1u, 68u);
    folder(44u, 0u, 0u, 1u, 2004u);
    folder(45u, 0u, 0u, 1u, 2048u);  /* the last record of a folder of one full sector */
    folder(46u, 0u, 0u, 2u, 44u);    /* in the middle, with one more sector after it */
    folder(77u, 0u, 0u, 2u, 1408u);  /* all three games' songs */
    folder(44u, 0u, 1u, 1u, 2046u);  /* two bytes short: Yaul's walk has it */
    folder(44u, 1u, 0u, 1u, 2044u);
    folder(44u, 1u, 1u, 2u, 42u);    /* four bytes of zeros at the sector's end */
    folder(47u, 49u, 0u, 2u, 2048u); /* two full sectors, a record on both ends */
    folder(93u, 0u, 0u, 3u, 88u);    /* the second sector ends with 24 bytes of zeros */
}

/* The root's records on a sector's end, a folder's own among them; a folder in a folder is passed over. */
static void test_folders(void) {
    start_disc();
    open_dir(ROOT);
    files(44u, 9);
    put("ABCDEFGHIJK", 11u, true, D, 0u);
    assert(g_at == (ROOT + 1u) * 2048u);
    put("EE", 2u, true, E, 0u);
    assert(close_dir() == 2u);
    open_dir(D);
    files(44u, 9);
    put("NESTEDNESTE", 11u, true, E, 0u);
    assert(close_dir() == 1u && g_at == (D + 1u) * 2048u);
    open_dir(E);
    files(45u, 9);
    assert(close_dir() == 1u);
    assert(sat_pak_init() && g_reads == 5u);
    for (uint32_t i = 0; i < 133u; i++) assert(have(i < 44u ? "" : i < 88u ? "ABCDEFGHIJK/" : "EE/", i, 9));
    check_handed_over();
}

/* A listing of SAT_PAK_LIST_MAX may be cut short, and is refused: no file is lost in silence. */
static void test_limit(void) {
    folder(SAT_PAK_LIST_MAX - 1u, 0u, 0u, 5u, 352u);
    files(1u, 9);
    (void)close_dir();
    assert(!sat_pak_init());
    check_handed_over();
}

static void test_failures(void) {
    sat_pak_loc_t loc;
    start_disc();
    open_dir(ROOT);
    put("M.BIN;1", 7u, false, 99u, 1u);
    put("DD", 2u, true, D, 0u);
    put("EE", 2u, true, E, 0u);
    (void)close_dir();
    open_dir(D), files(46u, 9), (void)close_dir();
    open_dir(E), files(1u, 9), (void)close_dir();
    assert(sat_pak_init() && g_reads == 5u && !sat_pak_find("DD/M.BIN", &loc));
    static const unsigned k_fail[][2] = { { ROOT, 2u }, { D, 3u }, { D + 1, 4u }, { E, 5u } };
    for (unsigned k = 0; k < 4u; k++) {
        g_fail_at = k_fail[k][0];
        g_reads = 0u;
        assert(!sat_pak_init() && !sat_pak_find("M.BIN", &loc) && g_reads == k_fail[k][1]);
    }
}

int main(void) {
    test_places();
    test_folders();
    test_limit();
    test_failures();
    puts("sat_pak: ok");
    return 0;
}
