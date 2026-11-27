/* Host tests for the results file's text helpers (EXP-0035, Task 12). */
#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "../../saturn/card/card_text.h"

static void test_crc32(void) {
    assert(card_crc32("123456789", 9) == 0xCBF43926u);
    assert(card_crc32("", 0) == 0u);
    /* zlib.crc32(b"A\n") */
    assert(card_crc32("A\n", 2) == 0x486E85A5u);
}

static void test_name(void) {
    char out[13];
    memset(out, 'x', sizeof(out));
    card_name("SORB", 1, out);
    assert(strcmp(out, "SORB0001.TXT") == 0);
    card_name("SORB", 9999, out);
    assert(strcmp(out, "SORB9999.TXT") == 0);
    card_name("SORP", 42, out);
    assert(strcmp(out, "SORP0042.TXT") == 0);
    card_name("SORB", 1234, out);
    assert(strcmp(out, "SORB1234.TXT") == 0);
}

static void test_seal(void) {
    char buf[32];
    memset(buf, '#', sizeof(buf));
    memcpy(buf, "A\n", 2);
    assert(card_seal(buf, 2, sizeof(buf)) == 15u);
    assert(memcmp(buf, "A\nEND 486e85a5\n", 15) == 0);
    /* The sealed length is exact: the byte after it is untouched. */
    assert(buf[15] == '#');

    /* Exactly enough room is enough; one byte less returns 0 and writes nothing. */
    memset(buf, '#', sizeof(buf));
    memcpy(buf, "A\n", 2);
    assert(card_seal(buf, 2, 14u) == 0u);
    assert(buf[2] == '#');
    assert(card_seal(buf, 2, 15u) == 15u);
    assert(memcmp(buf, "A\nEND 486e85a5\n", 15) == 0);

    /* Size past the capacity cannot be sealed. */
    assert(card_seal(buf, 40u, 32u) == 0u);

    /* An empty body is sealed with the CRC of nothing. */
    assert(card_seal(buf, 0, sizeof(buf)) == 13u);
    assert(memcmp(buf, "END 00000000\n", 13) == 0);
}

/* A second, independent statement of the probe pattern: byte i of block n. */
static uint8_t probe_byte(unsigned n, unsigned i) {
    if (i == 2047u) {
        return '\n';
    }
    const unsigned v = (n * 31u + i * 7u + i / 256u) % 256u;
    return (uint8_t)(32u + v % 95u);
}

static void check_block(unsigned n, const char *first16, const uint8_t *spot) {
    uint8_t block[2048];
    memset(block, 0xEE, sizeof(block));
    card_probe_fill(block, n);
    /* Values computed outside this program (Python). */
    assert(memcmp(block, first16, 16) == 0);
    static const unsigned at[6] = {255u, 256u, 257u, 300u, 2046u, 2047u};
    for (unsigned k = 0; k < 6u; k++) {
        assert(block[at[k]] == spot[k]);
    }
    for (unsigned i = 0; i < sizeof(block); i++) {
        assert(block[i] == probe_byte(n, i));
        assert(block[i] == '\n' ? i == 2047u : (block[i] >= 0x20 && block[i] < 0x7F));
    }
}

static void test_probe_fill(void) {
    static const uint8_t spot0[6] = {91, 33, 40, 85, 91, 10};
    static const uint8_t spot19[6] = {102, 110, 117, 67, 102, 10};
    check_block(0, " '.5<CJQX_fmt{#*", spot0);
    check_block(19, "mt{#*18?FMT[bipw", spot19);
}

int main(void) {
    test_crc32();
    test_name();
    test_seal();
    test_probe_fill();
    return 0;
}
