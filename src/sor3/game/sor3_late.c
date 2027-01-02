/*
 * What no open pack has (research/m4.1e-sor3-budget.md, section 8). A verification build
 * stops with the address. The shipping build, with SOR3_LATE_READS, reads it from the
 * edition's *_ALL.PAK, waits, goes on and counts it; a stream that nobody knows stops it too.
 */
#define SOR3_DATA_ITSELF
#include "sor3_game.h"
#include "sor3_packs.h"

enum {
    SECTOR = 2048,
    INDEX = 0x300000, /* the file: the cartridge, the streams' index, the streams */
    INDEX_BYTES = 2 * SECTOR,
    STREAMS = INDEX + INDEX_BYTES,
    PLAIN_MAX = 2048,
    TABLE_MAX = 160, /* pack_sor3.py stops at a longer table */
};

uint32_t sor3_late_count, sor3_late_last[4];

#if defined(SOR3_LATE_READS)
uint8_t *sor3_late_slots;

/* Where in the file each slot begins, and when it was last asked. A slot asked longest ago
 * is used again, so a pointer is good through three later asks. */
static uint32_t s_from[SOR3_LATE_SLOTS], s_asked[SOR3_LATE_SLOTS], s_clock;

static const uint8_t *late(uint32_t at, uint32_t len) {
    uint32_t oldest = 0u;
    s_clock++;
    for (uint32_t i = 0u; i < SOR3_LATE_SLOTS; i++) {
        uint8_t *const slot = sor3_late_slots + i * SOR3_LATE_SLOT_BYTES;
        if (s_asked[i] != 0u && at >= s_from[i] && at + len <= s_from[i] + SOR3_LATE_SLOT_BYTES) {
            s_asked[i] = s_clock;
            return slot + (at - s_from[i]);
        }
        if (s_asked[i] < s_asked[oldest]) oldest = i;
    }
    uint8_t *const slot = sor3_late_slots + oldest * SOR3_LATE_SLOT_BYTES;
    s_from[oldest] = at / SECTOR * SECTOR;
    s_asked[oldest] = s_clock;
    sor3_late_last[sor3_late_count++ % 4u] = at;
    sor3_late_read(at / SECTOR, slot);
    return slot + at % SECTOR;
}

/* The last stream asked for, so that its next piece is one ask and not three. */
static uint32_t s_stream, s_stream_at, s_stream_size;

static bool find_stream(uint32_t addr) {
    if (s_stream_size != 0u && s_stream == addr) return true;
    const uint8_t *const index = late(INDEX, INDEX_BYTES);
    uint32_t lo = 0u;
    uint32_t hi = INDEX_BYTES / 6u;
    while (lo < hi) { /* filled up with $FF, so sorted to its end */
        const uint32_t mid = (lo + hi) >> 1;
        const uint8_t *const e = index + 6u * mid;
        const uint32_t there = (uint32_t)e[0] << 16 | (uint32_t)sor3_be16(e + 1);
        if (there == addr) {
            s_stream_at = STREAMS + ((uint32_t)e[3] << 16 | (uint32_t)sor3_be16(e + 4)) + 8u;
            s_stream_size = sor3_be32(late(s_stream_at - 8u, 8u));
            s_stream = addr;
            return true;
        }
        if (there < addr) lo = mid + 1u;
        else hi = mid;
    }
    return false;
}

const uint8_t *sor3_data_missing(uint32_t addr, uint32_t len) {
    if (addr >= INDEX || len > PLAIN_MAX || addr + len > INDEX) sor3_stop(SOR3_STOP_DATA, addr, len);
    return late(addr, len);
}
#else
const uint8_t *sor3_data_missing(uint32_t addr, uint32_t len) { sor3_stop(SOR3_STOP_DATA, addr, len); }
#endif

uint32_t sor3_stream_size(uint32_t addr) {
    uint32_t size;
    if (sor3_pack_stream(addr, &size) != NULL) return size;
#if defined(SOR3_LATE_READS)
    if (find_stream(addr)) return s_stream_size;
#endif
    sor3_stop(SOR3_STOP_STREAM, addr, 0u);
}

const uint8_t *sor3_stream(uint32_t addr, uint32_t offset, uint32_t len) {
    uint32_t size;
    const uint8_t *const p = sor3_pack_stream(addr, &size);
    if (p != NULL && offset <= size && len <= size - offset) return p + offset;
#if defined(SOR3_LATE_READS)
    if (p == NULL && len <= PLAIN_MAX && find_stream(addr) && offset <= s_stream_size && len <= s_stream_size - offset) {
        return late(s_stream_at + offset, len);
    }
#endif
    sor3_stop(SOR3_STOP_STREAM, addr, offset);
}

/* The packs have it as an entry two bytes behind the stream's own; the file for late reads
 * has it in the cartridge. */
const uint8_t *sor3_stream_table(uint32_t addr) {
    uint32_t size;
    const uint8_t *const p = sor3_pack_stream(addr + 2u, &size);
    return p != NULL ? p : sor3_data_missing(addr + 2u, TABLE_MAX);
}
