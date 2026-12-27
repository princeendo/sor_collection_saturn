#include "sat_pak.h"

#include <string.h>

#include <yaul.h>

#include "boot_handoff.h"
#include "sat_cd.h"

static bool s_ready;
static bool s_unread; /* a listing's sector */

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

/* cdfs's sector reader. cdfs is not told of a failure and walks what it is given: a
 * directory sector with no entries that says the directory is one sector long ends the walk. */
static void
list_sector_read(sector_t sector, void *ptr)
{
    if (!s_unread && sat_cd_read(sector + 150u, 1u, ptr)) {
        /* cdfs drops a record that ends on the sector's last byte (D-164). A byte shorter it is
         * kept, and the walk goes on to the next sector as before: the length only steps on. (In
         * the volume descriptor this can only touch the last 255 bytes, which nobody reads.) */
        uint8_t *r = ptr;
        const uint8_t *const end = r + 2048;
        while (*r != 0u && r + *r < end) r += *r;
        if (r + *r == end) --*r;
        return;
    }
    s_unread = true;
    memset(ptr, 0, 2048u);
    ((uint8_t *)ptr)[16] = 2048u >> 8;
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
    s_ready = false;
    s_unread = false;
    sat_cd_reset();
    sat_pak_table_reset();
    cdfs_filelist_init(&list, entries, list_sector_read, SAT_PAK_LIST_MAX);
    cdfs_filelist_root_read(&list);
    if (s_unread || list.entries_count == 0u) return false;
    uint32_t ndirs = 0;
    for (uint32_t i = 0; i < list.entries_count; i++) {
        if (list.entries[i].type != CDFS_ENTRY_TYPE_DIRECTORY) continue;
        if (ndirs == SAT_PAK_MAX_DIRS - 1u) return false;
        dirs[ndirs++] = list.entries[i];
    }
    if (!add_listing("", &list, files)) return false;
    for (uint32_t i = 0; i < ndirs; i++) {
        cdfs_filelist_init(&list, entries, list_sector_read, SAT_PAK_LIST_MAX);
        cdfs_filelist_read(&list, dirs[i]);
        if (!add_listing(dirs[i].name, &list, files)) return false;
    }
    s_ready = !s_unread;
    return s_ready;
}

bool
sat_pak_find(const char *name, sat_pak_loc_t *loc)
{
    return s_ready && sat_pak_table_find(name, loc);
}

bool
sat_pak_read(uint32_t fad, uint32_t size, void *dst)
{
    return sat_cd_read(fad, sat_pak_sector_round(size) / 2048u, dst);
}
