/* Synthetic tests for the Z80 DAC driver model (EXP-0021, EXP-0054). */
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
    return md_dac_run(dac, INT64_MAX, out, cap);
}

static void put16(uint8_t *at, uint16_t v) {
    at[0] = (uint8_t)v;
    at[1] = (uint8_t)(v >> 8);
}

/*
 * The second game's form of the driver (EXP-0054), with its code bytes that
 * the model reads: the local table at $01BF (LD IY,$01BF; CP $05), the
 * bank-stepping loop over counts at $0010 (LD HL,($1FFA); LD IX,$0010;
 * CP (IX+0)), the banked table at ($1FF8) = $8000 and the window at ($1FFA).
 * Banked pointers are relative to ($1FF8).
 */
static uint8_t rom[0x20000];

static void test_second_game_layout(void) {
    static const uint8_t table[16] = { 3, 1, 2, 3, 4, 5, 6, 7, 0xF9, 0xFA, 0xFB, 0xFC,
                                       0xFD, 0xFE, 0xFF, 0x10 };
    static const uint8_t iy[] = { 0x11, 0x00, 0x00, 0xFD, 0x21, 0xBF, 0x01, 0xFE, 0x05 };
    static const uint8_t ix[] = { 0x2A, 0xFA, 0x1F, 0xDD, 0x21, 0x10, 0x00, 0xDD, 0xBE, 0x00 };
    memset(zram, 0, sizeof(zram));
    memset(rom, 0, sizeof(rom));
    memcpy(zram + 0x0050u, iy, sizeof(iy));
    memcpy(zram + 0x006Cu, ix, sizeof(ix));
    zram[0x0010] = 2u; /* samples in the first bank, then the second */
    zram[0x0011] = 3u;
    put16(zram + 0x1FF8u, 0x8000u);
    put16(zram + 0x1FFAu, 0x8000u); /* window at $008000: L = $00, H bit 7 = A15 */

    /* Local request $81: the table at $01BF. */
    uint8_t *e = zram + 0x01BFu;
    put16(e, 0x0400u);
    put16(e + 2u, 18u);
    e[4] = 1u;
    memcpy(zram + 0x0400u, table, 16u);
    zram[0x0410] = 0x20u;
    zram[0x0411] = 0x01u;

    /* Banked: $8A is the first bank's entry 0 at $008000; $8C is past its two
     * entries, so the second bank's ($010000) entry 0. */
    uint8_t *b0 = rom + 0x8000u;
    put16(b0, 0x0010u);
    put16(b0 + 2u, 18u);
    b0[4] = 2u;
    memcpy(b0 + 0x10u, table, 16u);
    b0[0x20] = 0x30u;
    b0[0x21] = 0x01u;
    uint8_t *b1 = rom + 0x10000u;
    put16(b1, 0x0100u);
    put16(b1 + 2u, 20u);
    b1[4] = 5u;
    memcpy(b1 + 0x100u, table, 16u);

    md_dac_play_t play;
    assert(md_dac_lookup(zram, rom, sizeof(rom), 0x81u, &play));
    assert(play.bank == MD_DAC_LOCAL && play.ptr == 0x0400u && play.len == 18u && play.delay == 1u);
    assert(!play.pan && play.data == zram);

    assert(md_dac_lookup(zram, rom, sizeof(rom), 0x8Au, &play));
    assert(play.bank == 0x008000u && play.ptr == 0x8010u && play.len == 18u && play.delay == 2u);
    assert(play.pan && play.data == rom + 0x8000u);

    assert(md_dac_lookup(zram, rom, sizeof(rom), 0x8Cu, &play));
    assert(play.bank == 0x010000u && play.ptr == 0x8100u && play.len == 20u && play.delay == 5u);

    /* Past the ROM: a stop. */
    put16(zram + 0x1FFAu, 0x0002u);
    assert(!md_dac_lookup(zram, rom, sizeof(rom), 0x8Au, &play) && play.pan);
    put16(zram + 0x1FFAu, 0x8000u);

    /* The banked sample decodes from ROM: delta 3, then three repeats. */
    md_dac_t dac;
    md_dac_write_t w[16];
    md_dac_init(&dac);
    md_dac_request(&dac, zram, rom, sizeof(rom), 0x8Au, 0);
    static const uint8_t expect[8] = { 0x83, 0x86, 0x89, 0x8C, 0x8F, 0x92, 0x95, 0x96 };
    assert(run_all(&dac, w, 16u) == 8u);
    for (size_t i = 0; i < 8u; i++) {
        assert(w[i].value == expect[i]);
    }
    assert(dac.unsupported == 0u);

    /*
     * The $1FF6 timeline counts the Z80's waits on the ROM window (EXP-0061):
     * after the first write, 6 T for each write that reads a nibble (L0f,
     * H0f, L) and 3 for each repeat (four), 30 T in all; then the driver
     * clears the byte 101 + 13 * delay T after the last write.
     */
    md_dac_init(&dac);
    md_dac_request(&dac, zram, rom, sizeof(rom), 0x8Au, 0);
    assert(dac.flag_live && md_dac_flag(&dac, 0) == 0x09u);
    assert(run_all(&dac, w, 16u) == 8u);
    const int64_t end = w[7].mclk + 30 * 15 + (101 + 13 * 2) * 15;
    assert(md_dac_flag(&dac, end - 1) == 0x09u);
    assert(md_dac_flag(&dac, end) == 0u);
}

/* The driver's $1FF6 byte (EXP-0061), with the first game's local table. */
static void test_flag(const uint8_t *sample) {
    md_dac_t dac;
    md_dac_write_t w[16];
    memset(zram, 0, sizeof(zram));
    put_entry(0, 0x0400u, sample, 18u, 1u);
    put_entry(4, 0x0400u, sample, 0u, 1u);
    put_entry(5, 0x0400u, sample, 18u, 1u);
    put_entry(6, 0x0400u, sample, 0u, 1u);

    /* Index 5 sets it at the pick-up; the end clears it. */
    md_dac_init(&dac);
    assert(!dac.flag_live);
    md_dac_request(&dac, zram, NULL, 0u, 0x86u, 1000);
    assert(dac.flag_live && md_dac_flag(&dac, 1000) == 5u);
    assert(run_all(&dac, w, 16u) == 8u);
    const int64_t end = w[7].mclk + (101 + 13) * 15;
    assert(md_dac_flag(&dac, end - 1) == 5u && md_dac_flag(&dac, end) == 0u);

    /* While the 68000 holds the bus, the Z80 and the byte wait. */
    md_dac_init(&dac);
    md_dac_request(&dac, zram, NULL, 0u, 0x86u, 1000);
    md_dac_bus(&dac, true, 2000);
    md_dac_request(&dac, zram, NULL, 0u, 0x86u, 2500); /* seen as at 2000 */
    assert(md_dac_flag(&dac, end + 9000) == 5u);
    md_dac_bus(&dac, false, 7000);
    /* The second request is picked up at the first's first write (16,900). */
    const int64_t end2 = end - 1000 + (1000 + 1060 * 15) + 5000;
    assert(md_dac_flag(&dac, end2 - 1) == 5u && md_dac_flag(&dac, end2) == 0u);

    /* A drum (index 0) picked up after the byte in progress clears it. */
    md_dac_init(&dac);
    md_dac_request(&dac, zram, NULL, 0u, 0x86u, 1000);
    assert(md_dac_flag(&dac, 2000) == 5u);
    md_dac_request(&dac, zram, NULL, 0u, 0x81u, 3000);
    assert(md_dac_flag(&dac, 1000 + 1060 * 15 - 1) == 5u);
    assert(md_dac_flag(&dac, 1000 + 1060 * 15) == 0u);

    /* A stop ($80) leaves it; index 4 (zero length) clears it; index 6
     * with zero length sets it until the next request. */
    md_dac_init(&dac);
    md_dac_request(&dac, zram, NULL, 0u, 0x86u, 1000);
    md_dac_request(&dac, zram, NULL, 0u, 0x80u, 2000);
    assert(md_dac_flag(&dac, 10000000) == 5u);
    md_dac_request(&dac, zram, NULL, 0u, 0x85u, 10000000);
    assert(md_dac_flag(&dac, 10000000) == 0u);
    md_dac_request(&dac, zram, NULL, 0u, 0x87u, 10000001);
    assert(md_dac_flag(&dac, 20000000) == 6u);

    /* A Z80 reset hands the byte back to Z80 RAM. */
    md_dac_flag_reset(&dac);
    assert(!dac.flag_live);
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
    md_dac_request(&dac, zram, NULL, 0u, 0x81u, 1000);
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
    assert(!dac.out.active);

    /* A stop request (zero length) ends playback without writes. */
    md_dac_request(&dac, zram, NULL, 0u, 0x81u, 0);
    assert(md_dac_run(&dac, 1000 + 1060 * 15 + 1, w, 16u) == 1u);
    md_dac_request(&dac, zram, NULL, 0u, 0x85u, 2000);
    assert(run_all(&dac, w, 16u) == 0u && !dac.out.active);

    /* Banked requests with no ROM to read are counted and stop playback. */
    put16(zram + 0x1FF8u, 0x8000u);
    md_dac_request(&dac, zram, NULL, 0u, 0x8Au, 0);
    assert(dac.unsupported == 1u && !dac.out.active);

    test_flag(sample);
    test_second_game_layout();
    return 0;
}
