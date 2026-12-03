#ifndef SAT_MANIFEST_H
#define SAT_MANIFEST_H

/*
 * MANIFEST.BIN executable table (written by tools/disc/manifest.py; big-
 * endian). M0.2 defines the header and the executable entries; M0.3 adds
 * editions, track lists and the per-file CRC of every pack after them.
 *
 *   0  "SJMF"  magic
 *   4  u16     version (1)
 *   6  u16     entry count
 *   8  entries of 24 bytes: char name[12] (NUL-padded ISO name),
 *      u32 target (exec_target_t), u32 byte_size, u32 crc32
 *   .. u32     CRC-32 of every byte before it
 */

#include <stdint.h>

#define SAT_MANIFEST_MAGIC   0x534A4D46u /* "SJMF" */
#define SAT_MANIFEST_VERSION 1u
#define SAT_MANIFEST_MAX     (8u * 1024u)

typedef struct {
    char name[12];
    uint32_t target;
    uint32_t byte_size;
    uint32_t crc32;
} sat_manifest_entry_t;

_Static_assert(sizeof(sat_manifest_entry_t) == 24, "manifest entry is 24 bytes");

#endif
