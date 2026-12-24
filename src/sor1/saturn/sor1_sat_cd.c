/*
 * Every way SOR1.BIN starts a read of the disc (M3.3-load). saturn/disc/Makefile renames the
 * four libyaul calls to these for all of SOR1.BIN's sources; the link's --wrap does not reach
 * them, as libyaul is LTO code too. Each read is reported to sor1_sat_load.c.
 */
#undef cd_block_cmd_disk_play
#undef cd_block_sectors_read
#undef cdfs_filelist_root_read
#undef cdfs_filelist_read
#include <yaul.h>

#include "sor1_sat.h"

int sor1_cd_block_cmd_disk_play(int32_t mode, fad_t fad, int32_t sectors);
int sor1_cd_block_sectors_read(fad_t fad, void *to, uint32_t size);
void sor1_cdfs_filelist_root_read(cdfs_filelist_t *list);
void sor1_cdfs_filelist_read(cdfs_filelist_t *list, const cdfs_filelist_entry_t entry);

int sor1_cd_block_cmd_disk_play(int32_t mode, fad_t fad, int32_t sectors) {
    sor1_sat_load_note_read(fad);
    return cd_block_cmd_disk_play(mode, fad, sectors);
}

int sor1_cd_block_sectors_read(fad_t fad, void *to, uint32_t size) {
    sor1_sat_load_note_read(fad);
    return cd_block_sectors_read(fad, to, size);
}

void sor1_cdfs_filelist_root_read(cdfs_filelist_t *list) {
    sor1_sat_load_note_read(0u);
    cdfs_filelist_root_read(list);
}

void sor1_cdfs_filelist_read(cdfs_filelist_t *list, const cdfs_filelist_entry_t entry) {
    sor1_sat_load_note_read(0u);
    cdfs_filelist_read(list, entry);
}
