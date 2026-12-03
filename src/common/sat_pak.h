#ifndef SAT_PAK_H
#define SAT_PAK_H

/*
 * CD file loader (master plan §2.2): root-directory lookup through Yaul's
 * cdfs and whole-file reads by FAD. The 4 MiB cartridge cache arrives with
 * the packers (M2.1b); M0.2 loads executables and MANIFEST.BIN.
 */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t fad;
    uint32_t size;
} sat_pak_loc_t;

/* Read the root directory (once per boot). */
bool sat_pak_init(void);
/* Locate a file by ISO name: "LAUNCHER.BIN" in the root, or one level
 * down as "AUDIO/S2_01.ADP" (the subdirectory's listing is cached). */
bool sat_pak_find(const char *name, sat_pak_loc_t *loc);
/* Read `size` bytes from `fad` into `dst`, which must hold the size
 * rounded up to whole 2,048-byte sectors. */
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst);

static inline uint32_t
sat_pak_sector_round(uint32_t size)
{
    return (size + 2047u) & ~2047u;
}

#endif
