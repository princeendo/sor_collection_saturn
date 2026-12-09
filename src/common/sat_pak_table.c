/*
 * The disc's file table (INV-005 sat_pak contract): every directory is
 * listed once at sat_pak_init, then lookups only search this table, so no
 * CD directory read happens after boot. No Yaul here (host-tested).
 */
#include "sat_pak.h"

#include <string.h>

typedef struct {
    char name[SAT_PAK_NAME];
    uint16_t first, count;
} sat_pak_dir_t;

static sat_pak_file_t s_files[SAT_PAK_MAX_FILES];
static sat_pak_dir_t s_dirs[SAT_PAK_MAX_DIRS];
static uint32_t s_nfiles, s_ndirs;

/* A stored name (12 bytes, NUL-padded) against a C string. */
static int name_cmp(const char *stored, const char *s) {
    const int c = strncmp(stored, s, SAT_PAK_NAME);
    return c != 0 ? c : strlen(s) > SAT_PAK_NAME ? -1 : 0;
}

void sat_pak_table_reset(void) { s_nfiles = s_ndirs = 0u; }

bool sat_pak_table_add(const char *dir, const sat_pak_file_t *files, uint32_t count) {
    if (strlen(dir) >= SAT_PAK_NAME || s_ndirs >= SAT_PAK_MAX_DIRS || count > SAT_PAK_MAX_FILES - s_nfiles) {
        return false;
    }
    sat_pak_dir_t *const d = &s_dirs[s_ndirs++];
    memset(d->name, 0, sizeof(d->name));
    strcpy(d->name, dir);
    d->first = (uint16_t)s_nfiles;
    d->count = (uint16_t)count;
    /* Insertion sort by name: lookups binary-search. */
    for (uint32_t i = 0; i < count; i++) {
        const sat_pak_file_t f = files[i];
        uint32_t j = s_nfiles + i;
        while (j > d->first && strncmp(s_files[j - 1u].name, f.name, SAT_PAK_NAME) > 0) {
            s_files[j] = s_files[j - 1u];
            j--;
        }
        s_files[j] = f;
    }
    s_nfiles += count;
    return true;
}

bool sat_pak_table_find(const char *path, sat_pak_loc_t *loc) {
    const char *const slash = strchr(path, '/');
    const size_t dlen = slash != NULL ? (size_t)(slash - path) : 0u;
    const char *const name = slash != NULL ? slash + 1 : path;
    for (uint32_t i = 0; i < s_ndirs; i++) {
        const sat_pak_dir_t *const d = &s_dirs[i];
        if (strlen(d->name) != dlen || strncmp(d->name, path, dlen) != 0) continue;
        uint32_t lo = d->first, hi = (uint32_t)d->first + d->count;
        while (lo < hi) {
            const uint32_t mid = (lo + hi) / 2u;
            const int c = name_cmp(s_files[mid].name, name);
            if (c == 0) {
                loc->fad = s_files[mid].fad;
                loc->size = s_files[mid].size;
                return true;
            }
            if (c < 0) lo = mid + 1u; else hi = mid;
        }
        return false;
    }
    return false;
}

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

/* The manifest's extension lists every pack and track file with its size
 * (sat_manifest.h): each must be on the disc at that size. The extension's
 * CRC is checked by its readers; this only needs its layout. */
const char *sat_pak_manifest_check(const uint8_t *blob, uint32_t size) {
    if (size < 8u) return "MANIFEST.BIN";
    const uint32_t at = 8u + 24u * be16(blob + 6) + 4u;
    if (at + 12u > size || be32(blob + at) != 0x534A4D58u) return "MANIFEST.BIN";
    const uint32_t nfiles = be16(blob + at + 6);
    const uint32_t files = at + 12u + 8u * be16(blob + at + 4);
    if (files + 32u * nfiles > size) return "MANIFEST.BIN";
    for (uint32_t i = 0; i < nfiles; i++) {
        const uint8_t *const e = blob + files + 32u * i;
        if (e[23] != 0u) return "MANIFEST.BIN";
        sat_pak_loc_t loc;
        if (!sat_pak_table_find((const char *)e, &loc) || loc.size != be32(e + 24)) return (const char *)e;
    }
    return 0;
}
