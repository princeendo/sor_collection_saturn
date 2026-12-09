#ifndef SAT_PAK_H
#define SAT_PAK_H

/*
 * CD file loader (master plan §2.2): root-directory lookup through Yaul's
 * cdfs and whole-file reads by FAD (M0.2), and the SPAK container the
 * packers write (M2.1b, tools/pack/spak.py): a sorted index from cartridge
 * address to unpacked bytes, looked up by binary search (§5.1). The 4 MiB
 * cartridge cache arrives with the game that uses it (M2.3).
 */

#include <stdbool.h>
#include <stdint.h>

typedef struct {
    uint32_t fad;
    uint32_t size;
} sat_pak_loc_t;

/* List the root and every subdirectory once (per boot). False when the
 * disc has no listing or a listing may be truncated (SAT_PAK_LIST_MAX). */
bool sat_pak_init(void);
/* Locate a file by ISO name: "LAUNCHER.BIN" in the root, or one level
 * down as "AUDIO/S2_01.ADP". Searches the table only: no CD read. */
bool sat_pak_find(const char *name, sat_pak_loc_t *loc);

#define SAT_PAK_NAME      12u  /* ISO 8.3 name, NUL-padded; 12 characters leave no NUL */
#define SAT_PAK_MAX_FILES 384u
#define SAT_PAK_MAX_DIRS  8u   /* root included */
#define SAT_PAK_LIST_MAX  192u /* a listing this full may be truncated */

typedef struct {
    char name[SAT_PAK_NAME];
    uint32_t fad;
    uint32_t size;
} sat_pak_file_t;

/* sat_pak_table.c (no Yaul): the table sat_pak_init fills. dir "" is the
 * root; a path is "NAME" or "DIR/NAME". */
void sat_pak_table_reset(void);
bool sat_pak_table_add(const char *dir, const sat_pak_file_t *files, uint32_t count);
bool sat_pak_table_find(const char *path, sat_pak_loc_t *loc);
/* NULL when every file in MANIFEST.BIN's extension is on the disc at its
 * size; otherwise the first missing path, or "MANIFEST.BIN". */
const char *sat_pak_manifest_check(const uint8_t *blob, uint32_t size);
/* Read `size` bytes from `fad` into `dst`, which must hold the size
 * rounded up to whole 2,048-byte sectors. */
bool sat_pak_read(uint32_t fad, uint32_t size, void *dst);
/* Filter 0 passes only sectors fad .. fad + sectors - 1 (sectors 0: all).
 * Call before each disk play on filter 0: a selector reset does not stop
 * sectors of the last play from landing in the buffer after it, so a new
 * play could read them as its own (M2.3-audio, stream to stream). */
void sat_pak_cd_range(uint32_t fad, uint32_t sectors);

static inline uint32_t
sat_pak_sector_round(uint32_t size)
{
    return (size + 2047u) & ~2047u;
}

/* An SPAK loaded whole into memory (big-endian header, tools/pack/spak.py). */
typedef struct {
    const uint8_t *index; /* 16-byte entries: address, cartridge bytes, offset, size */
    const uint8_t *data;
    uint32_t count;
    uint32_t data_bytes;
    uint32_t data_crc; /* the header's CRC-32 of the data */
    uint8_t kind;
    uint8_t edition;
} sat_spak_t;

typedef enum {
    SAT_SPAK_OK = 0,
    SAT_SPAK_BAD_HEADER, /* magic, version, sizes or header CRC */
    SAT_SPAK_BAD_DATA,   /* data CRC */
    SAT_SPAK_BAD_INDEX,  /* entries out of order or past the data */
} sat_spak_result_t;

/* Check a loaded pack (`size` bytes at `blob`): header, index and data CRC. */
sat_spak_result_t sat_spak_open(sat_spak_t *pak, const void *blob, uint32_t size);
/* The same without the data CRC (a caller that checks data_crc itself, a
 * piece at a time). */
sat_spak_result_t sat_spak_open_index(sat_spak_t *pak, const void *blob, uint32_t size);
/* The bytes of the entry that starts at cartridge address `address` (or,
 * for raw data, the rest of the entry that holds it); NULL if none. */
const uint8_t *sat_spak_lookup(const sat_spak_t *pak, uint32_t address, uint32_t *size);
/* The same, searching only the entries [first, end): a caller that knows
 * where the entry holding `address` can be (a page directory built with
 * sat_spak_lower_bound) saves most of the search. NULL also when the entry
 * that holds `address` is outside the range. */
const uint8_t *sat_spak_lookup_range(const sat_spak_t *pak, uint32_t address, uint32_t *size,
                                     uint32_t first, uint32_t end);
/* The entry that starts exactly at `address`: its bytes, their count in
 * `size` and its length on the cartridge in `rom_bytes` (larger than `size`
 * for raw data; the packed length of an LZ stream stored unpacked). NULL if
 * no entry starts there. */
const uint8_t *sat_spak_entry(const sat_spak_t *pak, uint32_t address, uint32_t *size, uint32_t *rom_bytes);
/* The number of entries whose address is below `address`. */
uint32_t sat_spak_lower_bound(const sat_spak_t *pak, uint32_t address);

#endif
