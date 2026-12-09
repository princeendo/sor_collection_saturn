#include "sat_pak.h"

#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"

static bool s_ready;

/* One listing's files into the table. The listing (SAT_PAK_LIST_MAX
 * Yaul entries, 6 KiB) and its compacted copy use the Low WRAM scratch,
 * which nothing holds before the first pack load. */
static bool add_listing(const char *dir, const cdfs_filelist_t *list, sat_pak_file_t *files) {
    if (list->entries_count >= SAT_PAK_LIST_MAX) return false; /* may be truncated */
    uint32_t n = 0;
    for (uint32_t i = 0; i < list->entries_count; i++) {
        const cdfs_filelist_entry_t *const e = &list->entries[i];
        if (e->type != CDFS_ENTRY_TYPE_FILE) continue;
        if (strlen(e->name) > SAT_PAK_NAME) return false;
        memset(files[n].name, 0, SAT_PAK_NAME);
        memcpy(files[n].name, e->name, strlen(e->name));
        files[n].fad = (uint32_t)e->starting_fad;
        files[n].size = (uint32_t)e->size;
        n++;
    }
    return sat_pak_table_add(dir, files, n);
}

bool
sat_pak_init(void)
{
    static cdfs_filelist_entry_t dirs[SAT_PAK_MAX_DIRS - 1u];
    cdfs_filelist_entry_t *const entries = (cdfs_filelist_entry_t *)SAT_LOW_SCRATCH_ADDR;
    sat_pak_file_t *const files = (sat_pak_file_t *)(SAT_LOW_SCRATCH_ADDR + SAT_PAK_LIST_MAX * sizeof(*entries));
    _Static_assert(SAT_PAK_LIST_MAX * (sizeof(cdfs_filelist_entry_t) + sizeof(sat_pak_file_t)) <= SAT_LOW_SCRATCH_SIZE,
                   "listing fits the scratch");
    cdfs_filelist_t list;
    sat_pak_cd_range(0u, 0u); /* the listing's reads: a range a last program left would block them */
    s_ready = false;
    sat_pak_table_reset();
    cdfs_filelist_default_init(&list, entries, SAT_PAK_LIST_MAX);
    cdfs_filelist_root_read(&list);
    if (list.entries_count == 0u) return false;
    uint32_t ndirs = 0;
    for (uint32_t i = 0; i < list.entries_count; i++) {
        if (list.entries[i].type != CDFS_ENTRY_TYPE_DIRECTORY) continue;
        if (ndirs == SAT_PAK_MAX_DIRS - 1u) return false;
        dirs[ndirs++] = list.entries[i];
    }
    if (!add_listing("", &list, files)) return false;
    for (uint32_t i = 0; i < ndirs; i++) {
        cdfs_filelist_default_init(&list, entries, SAT_PAK_LIST_MAX);
        cdfs_filelist_read(&list, dirs[i]);
        if (!add_listing(dirs[i].name, &list, files)) return false;
    }
    s_ready = true;
    return true;
}

bool
sat_pak_find(const char *name, sat_pak_loc_t *loc)
{
    return s_ready && sat_pak_table_find(name, loc);
}

bool
sat_pak_read(uint32_t fad, uint32_t size, void *dst)
{
    if (size == 0u) {
        return true;
    }
    sat_pak_cd_range(fad, sat_pak_sector_round(size) / 2048u);
    return cd_block_sectors_read((fad_t)fad, dst, sat_pak_sector_round(size)) == 0;
}

void
sat_pak_cd_range(uint32_t fad, uint32_t sectors)
{
    enum { FILTER_FAD_RANGE = 0x40u };
    if (sectors == 0u) {
        (void)cd_block_cmd_filter_mode_set(0u, 0u);
        return;
    }
    (void)cd_block_cmd_filter_range_set(0u, (fad_t)fad, sectors);
    (void)cd_block_cmd_filter_mode_set(FILTER_FAD_RANGE, 0u);
}
