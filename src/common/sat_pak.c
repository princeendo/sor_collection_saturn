#include "sat_pak.h"

#include <string.h>

#include <yaul.h>

#define ROOT_ENTRIES 32
#define DIR_ENTRIES 48

static cdfs_filelist_entry_t s_entries[ROOT_ENTRIES];
static cdfs_filelist_t s_filelist;
static bool s_ready;

bool
sat_pak_init(void)
{
    cdfs_filelist_default_init(&s_filelist, s_entries, ROOT_ENTRIES);
    cdfs_filelist_root_read(&s_filelist);
    s_ready = s_filelist.entries_count != 0u;
    return s_ready;
}

static const cdfs_filelist_entry_t *
list_find(const cdfs_filelist_t *list, const char *name, size_t len, cdfs_entry_type_t type)
{
    for (uint32_t i = 0; i < list->entries_count; i++) {
        const cdfs_filelist_entry_t *const e = &list->entries[i];
        if (e->type == type && strncmp(e->name, name, len) == 0 && e->name[len] == '\0') {
            return e;
        }
    }
    return NULL;
}

/* Subdirectory listing, read on demand and kept for repeat lookups. */
static cdfs_filelist_entry_t s_dir_entries[DIR_ENTRIES];
static cdfs_filelist_t s_dir_list;
static char s_dir_name[16];

bool
sat_pak_find(const char *name, sat_pak_loc_t *loc)
{
    if (!s_ready) {
        return false;
    }
    const char *const slash = strchr(name, '/');
    const cdfs_filelist_entry_t *e;
    if (slash == NULL) {
        e = list_find(&s_filelist, name, strlen(name), CDFS_ENTRY_TYPE_FILE);
    } else {
        const size_t dlen = (size_t)(slash - name);
        if (dlen == 0u || dlen >= sizeof(s_dir_name)) {
            return false;
        }
        if (strncmp(s_dir_name, name, dlen) != 0 || s_dir_name[dlen] != '\0') {
            const cdfs_filelist_entry_t *const dir =
                list_find(&s_filelist, name, dlen, CDFS_ENTRY_TYPE_DIRECTORY);
            if (dir == NULL) {
                return false;
            }
            cdfs_filelist_default_init(&s_dir_list, s_dir_entries, DIR_ENTRIES);
            cdfs_filelist_read(&s_dir_list, *dir);
            memcpy(s_dir_name, name, dlen);
            s_dir_name[dlen] = '\0';
        }
        e = list_find(&s_dir_list, slash + 1, strlen(slash + 1), CDFS_ENTRY_TYPE_FILE);
    }
    if (e == NULL) {
        return false;
    }
    loc->fad = (uint32_t)e->starting_fad;
    loc->size = (uint32_t)e->size;
    return true;
}

bool
sat_pak_read(uint32_t fad, uint32_t size, void *dst)
{
    if (size == 0u) {
        return true;
    }
    return cd_block_sectors_read((fad_t)fad, dst, sat_pak_sector_round(size)) == 0;
}
