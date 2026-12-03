#ifndef SAT_CRC32_H
#define SAT_CRC32_H

#include <stddef.h>
#include <stdint.h>

/*
 * CRC-32 (IEEE 802.3: reflected polynomial 0xEDB88320, initial and final
 * XOR 0xFFFFFFFF), the same value as Python's zlib.crc32, so MANIFEST.BIN
 * and the Backup RAM record can be checked on the host.
 *
 * sat_crc32_update(0, a, n) continues from a previous result:
 * crc(a + b) == sat_crc32_update(sat_crc32_update(0, a), b).
 */
uint32_t sat_crc32_update(uint32_t crc, const void *data, size_t size);

static inline uint32_t
sat_crc32(const void *data, size_t size)
{
    return sat_crc32_update(0u, data, size);
}

#endif
