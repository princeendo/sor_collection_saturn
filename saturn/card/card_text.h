/*
 * The bench results file's text helpers (EXP-0035, Task 12). This header
 * compiles on the host: it includes no Yaul header.
 */
#ifndef CARD_TEXT_H
#define CARD_TEXT_H

#include <stdint.h>

enum { CARD_PROBE_BLOCK = 2048 };

/* CRC-32, IEEE 802.3, as zlib.crc32. */
uint32_t card_crc32(const void *data, uint32_t size);

/* "SORB0001.TXT" for ("SORB", 1); n is 1..9999; out holds 13 bytes. */
void card_name(const char prefix[4], unsigned n, char out[13]);

/*
 * Append "END xxxxxxxx\n" (the CRC-32 of the first `size` bytes, 8 lowercase
 * hex digits) to buf, which holds `cap` bytes. Returns the new size, or 0 and
 * writes nothing if it does not fit.
 */
uint32_t card_seal(char *buf, uint32_t size, uint32_t cap);

/*
 * Fill one CARD_PROBE_BLOCK-byte block of the probe's pattern: byte i is
 * 0x20 + ((n * 31 + i * 7 + (i >> 8)) & 0xFF) % 95, the last byte a line feed.
 * tools/saturn/card_result.py probe_bytes() states the same pattern.
 */
void card_probe_fill(uint8_t *block, unsigned n);

#endif
