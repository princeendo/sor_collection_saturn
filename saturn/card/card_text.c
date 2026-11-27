/* The bench results file's text helpers (EXP-0035, Task 12); host and Saturn. */
#include "card_text.h"

/* Run once, at the end: compiled for size on the SH-2 (High WRAM is tight). */
#if defined(__GNUC__) && !defined(__clang__) && defined(__sh__)
#pragma GCC optimize ("Os")
#endif

enum { SEAL_LINE = 13 }; /* "END " + 8 hex characters + "\n" */

uint32_t
card_crc32(const void *data, uint32_t size)
{
    const uint8_t *bytes = data;
    uint32_t crc = 0xFFFFFFFFu;
    for (uint32_t i = 0; i < size; i++) {
        crc ^= bytes[i];
        for (int bit = 0; bit < 8; bit++) {
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
        }
    }
    return ~crc;
}

void
card_name(const char prefix[4], unsigned n, char out[13])
{
    for (int i = 0; i < 4; i++) {
        out[i] = prefix[i];
    }
    n %= 10000u;
    for (int i = 7; i >= 4; i--) {
        out[i] = (char)('0' + n % 10u);
        n /= 10u;
    }
    out[8] = '.';
    out[9] = 'T';
    out[10] = 'X';
    out[11] = 'T';
    out[12] = '\0';
}

uint32_t
card_seal(char *buf, uint32_t size, uint32_t cap)
{
    if (size > cap || cap - size < SEAL_LINE) {
        return 0;
    }
    const uint32_t crc = card_crc32(buf, size);
    char *line = buf + size;
    line[0] = 'E';
    line[1] = 'N';
    line[2] = 'D';
    line[3] = ' ';
    for (int i = 0; i < 8; i++) {
        const uint32_t nibble = (crc >> (28 - 4 * i)) & 0xFu;
        line[4 + i] = (char)(nibble < 10u ? '0' + nibble : 'a' + (nibble - 10u));
    }
    line[12] = '\n';
    return size + SEAL_LINE;
}

void
card_probe_fill(uint8_t *block, unsigned n)
{
    for (unsigned i = 0; i < CARD_PROBE_BLOCK; i++) {
        const unsigned value = (n * 31u + i * 7u + (i >> 8)) & 0xFFu;
        block[i] = (uint8_t)(0x20u + value % 95u);
    }
    block[CARD_PROBE_BLOCK - 1] = '\n';
}
