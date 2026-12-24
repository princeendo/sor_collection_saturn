#ifndef SAT_MANIFEST_H
#define SAT_MANIFEST_H

/*
 * MANIFEST.BIN (written by tools/disc/manifest.py; big-endian).
 *
 *   0  "SJMF"  magic
 *   4  u16     version (2; 1 had no extension)
 *   6  u16     entry count
 *   8  entries of 24 bytes: char name[12] (NUL-padded ISO name),
 *      u32 target (exec_target_t), u32 byte_size, u32 crc32
 *   .. u32     CRC-32 of every byte before it
 *
 * Extension (M0.3), right after that CRC:
 *   0  "SJMX"
 *   4  u16 edition count, u16 file count, u16 track count, u16 0
 *   12 editions, 8 bytes: u8 edition id (sat_bup.h), u8 game, u8 present
 *      (its cartridge is in local/inputs/), u8 playable (present, its game's
 *      BIN is the native game and all its packs are on the disc; M1.2),
 *      u32 cartridge SHA-256's first 4 bytes
 *   .. files, 32 bytes: char path[24] ("AUDIO/S2_13.ADP", "SOR2/SFX.PAK"),
 *      u32 byte size, u32 CRC-32
 *   .. tracks, 20 bytes: u8 game, u8 number, u16 file index, u32 loop start,
 *      u32 loop end, u32 total samples, u32 flags (bit 0 loop)
 *   .. u32 CRC-32 of the extension's bytes before it
 */

#include <stdint.h>

#define SAT_MANIFEST_MAGIC   0x534A4D46u /* "SJMF" */
#define SAT_MANIFEST_VERSION 2u
#define SAT_MANIFEST_EXT_MAGIC 0x534A4D58u /* "SJMX" */
#define SAT_MANIFEST_MAX     (8u * 1024u)

typedef struct {
    char name[12];
    uint32_t target;
    uint32_t byte_size;
    uint32_t crc32;
} sat_manifest_entry_t;

_Static_assert(sizeof(sat_manifest_entry_t) == 24, "manifest entry is 24 bytes");

#endif
