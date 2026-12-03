#include "sat_pak.h"

#include <string.h>

#include <yaul.h>

#define ROOT_ENTRIES 32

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

bool
sat_pak_find(const char *name, sat_pak_loc_t *loc)
{
    if (!s_ready) {
        return false;
    }
    for (uint32_t i = 0; i < s_filelist.entries_count; i++) {
        const cdfs_filelist_entry_t *const e = &s_filelist.entries[i];
        if (e->type == CDFS_ENTRY_TYPE_FILE && strcmp(e->name, name) == 0) {
            loc->fad = (uint32_t)e->starting_fad;
            loc->size = (uint32_t)e->size;
            return true;
        }
    }
    return false;
}

bool
sat_pak_read(uint32_t fad, uint32_t size, void *dst)
{
    if (size == 0u) {
        return true;
    }
    return cd_block_sectors_read((fad_t)fad, dst, sat_pak_sector_round(size)) == 0;
}
