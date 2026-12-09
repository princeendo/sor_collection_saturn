/*
 * SPAK reader (sat_pak.h, M2.1b): no Yaul, so the host tests run this file
 * (tests/c/test_sat_spak.c).
 */
#include <string.h>

#include "sat_crc32.h"
#include "sat_pak.h"

static uint32_t
be32(const uint8_t *p)
{
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

#define SPAK_HEADER 32u
#define SPAK_ENTRY  16u

sat_spak_result_t
sat_spak_open(sat_spak_t *pak, const void *blob, uint32_t size)
{
    const sat_spak_result_t r = sat_spak_open_index(pak, blob, size);
    if (r == SAT_SPAK_OK && sat_crc32(pak->data, pak->data_bytes) != pak->data_crc) {
        return SAT_SPAK_BAD_DATA;
    }
    return r;
}

sat_spak_result_t
sat_spak_open_index(sat_spak_t *pak, const void *blob, uint32_t size)
{
    const uint8_t *const p = (const uint8_t *)blob;
    if (size < SPAK_HEADER || memcmp(p, "SPAK", 4) != 0 || (p[4] << 8 | p[5]) != 1) {
        return SAT_SPAK_BAD_HEADER;
    }
    const uint32_t count = (uint32_t)(p[8] << 8 | p[9]);
    const uint32_t data_offset = be32(p + 12);
    const uint32_t data_bytes = be32(p + 16);
    if (count == 0u || SPAK_HEADER + SPAK_ENTRY * count > data_offset || data_offset > size ||
        data_bytes > size - data_offset) {
        return SAT_SPAK_BAD_HEADER;
    }
    const uint8_t *const index = p + SPAK_HEADER;
    if (sat_crc32_update(sat_crc32(p, 24u), index, SPAK_ENTRY * count) != be32(p + 24)) {
        return SAT_SPAK_BAD_HEADER;
    }
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t *const e = index + SPAK_ENTRY * i;
        if (be32(e + 8) > data_bytes || be32(e + 12) > data_bytes - be32(e + 8) ||
            (i != 0u && be32(e) <= be32(e - SPAK_ENTRY))) {
            return SAT_SPAK_BAD_INDEX;
        }
    }
    pak->index = index;
    pak->data = p + data_offset;
    pak->count = count;
    pak->data_bytes = data_bytes;
    pak->data_crc = be32(p + 20);
    pak->kind = p[6];
    pak->edition = p[7];
    return SAT_SPAK_OK;
}

uint32_t
sat_spak_lower_bound(const sat_spak_t *pak, uint32_t address)
{
    uint32_t lo = 0u;
    uint32_t hi = pak->count;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) >> 1;
        if (be32(pak->index + SPAK_ENTRY * mid) < address) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    return lo;
}

const uint8_t *
sat_spak_lookup(const sat_spak_t *pak, uint32_t address, uint32_t *size)
{
    return sat_spak_lookup_range(pak, address, size, 0u, pak->count);
}

const uint8_t *
sat_spak_lookup_range(const sat_spak_t *pak, uint32_t address, uint32_t *size, uint32_t first,
                      uint32_t end)
{
    /* The last entry in [first, end) whose address is at or below `address`. */
    uint32_t lo = first;
    uint32_t hi = end;
    while (lo < hi) {
        const uint32_t mid = (lo + hi) >> 1;
        if (be32(pak->index + SPAK_ENTRY * mid) <= address) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    if (lo == first) {
        return NULL;
    }
    const uint8_t *const e = pak->index + SPAK_ENTRY * (lo - 1u);
    const uint32_t start = be32(e);
    const uint32_t rom_bytes = be32(e + 4);
    const uint32_t offset = be32(e + 8);
    const uint32_t n = be32(e + 12);
    if (address == start) {
        *size = n;
        return pak->data + offset;
    }
    if (rom_bytes == n && address - start < n) { /* raw data: inside the entry */
        *size = n - (address - start);
        return pak->data + offset + (address - start);
    }
    return NULL;
}

const uint8_t *
sat_spak_entry(const sat_spak_t *pak, uint32_t address, uint32_t *size, uint32_t *rom_bytes)
{
    const uint32_t i = sat_spak_lower_bound(pak, address);
    if (i == pak->count || be32(pak->index + SPAK_ENTRY * i) != address) {
        return NULL;
    }
    const uint8_t *const e = pak->index + SPAK_ENTRY * i;
    *rom_bytes = be32(e + 4);
    *size = be32(e + 12);
    return pak->data + be32(e + 8);
}
