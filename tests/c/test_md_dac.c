/* Synthetic tests for the Z80 DAC driver model (EXP-0021). */
#include <assert.h>
#include <string.h>

#include "md_dac.h"

static uint8_t zram[MD_DAC_ZRAM_SIZE];

static void put_entry(unsigned index, uint16_t ptr, const uint8_t *sample, uint16_t len,
                      uint8_t delay) {
    unsigned e = 0x019Bu + 5u * index;
    zram[e] = (uint8_t)ptr;
    zram[e + 1u] = (uint8_t)(ptr >> 8);
    zram[e + 2u] = (uint8_t)len;
    zram[e + 3u] = (uint8_t)(len >> 8);
    zram[e + 4u] = delay;
    memcpy(zram + ptr, sample, len);
}

static size_t run_all(md_dac_t *dac, md_dac_write_t *out, size_t cap) {
    return md_dac_run(dac, zram, INT64_MAX, out, cap);
}

int main(void) {
    static const uint8_t table[16] = { 3, 1, 2, 3, 4, 5, 6, 7, 0xF9, 0xFA, 0xFB, 0xFC,
                                       0xFD, 0xFE, 0xFF, 0x10 };
    uint8_t sample[18];
    memcpy(sample, table, 16);
    sample[16] = 0x20; /* delta 2, then zero nibble: three repeats */
    sample[17] = 0x01;
    put_entry(0, 0x0400u, sample, 18u, 1u);
    put_entry(4, 0x0400u, sample, 0u, 1u);

    md_dac_t dac;
    md_dac_write_t w[16];
    md_dac_init(&dac);
    md_dac_request(&dac, zram, 0x81u, 1000);
    size_t n = run_all(&dac, w, 16u);
    static const uint8_t expect[8] = { 0x82, 0x84, 0x86, 0x88, 0x8A, 0x8C, 0x8E, 0x8F };
    assert(n == 8u);
    for (size_t i = 0; i < n; i++) {
        assert(w[i].value == expect[i]);
        assert((w[i].request != 0u) == (i == 0u));
    }
    /* First write after the setup time; then H->L0f (218+13) and L0f->L0r (219+13) T. */
    assert(w[0].mclk == 1000 + 1060 * 15);
    assert(w[1].mclk - w[0].mclk == 231 * 15);
    assert(w[2].mclk - w[1].mclk == 232 * 15);
    assert(!dac.active);

    /* A stop request (zero length) ends playback without writes. */
    md_dac_request(&dac, zram, 0x81u, 0);
    assert(md_dac_run(&dac, zram, 1000 + 1060 * 15 + 1, w, 16u) == 1u);
    md_dac_request(&dac, zram, 0x85u, 2000);
    assert(run_all(&dac, w, 16u) == 0u && !dac.active);

    /* Unsupported banked requests are counted and stop playback. */
    md_dac_request(&dac, zram, 0x8Au, 0);
    assert(dac.unsupported == 1u && !dac.active);
    return 0;
}
