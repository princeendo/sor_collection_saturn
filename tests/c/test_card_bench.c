/*
 * Host test of the bench results file's formatter (EXP-0035, Task 12b).
 *
 * Usage: test_card_bench OUT_DIR
 *
 * Writes synthetic files that tests/unit/test_card_bench.py feeds to
 * tools/saturn/card_result.parse: the C writer and the Python reader meet here
 * before the console. The synthetic values follow formulas that the Python
 * test states again:
 *   frame f (1-based): step = (f * 37) % 4000 + 100, convert = 65535 when
 *   f % 7 == 0 else (f * 13) % 3000, vblanks = 1 + f % 3;
 *   bucket b of 64: count = b * 11 + 1 when b % 3 == 0, else empty;
 *   bucket address = 0x06004000 + (b << 6).
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../../saturn/card/card_bench.h"
#include "../../saturn/card/card_text.h"

enum { CAP = 0x10000 - 4, BUCKETS = 64 };

static _Alignas(4) char buf[0x10000];

/* The screen as main.c prints it: escape sequences, pieces of lines. */
static const char *const k_screen[] = {
    ("\x1B[H\x1B[2J\n  SOR1 ROUTE BENCHMARK  2580 FRAMES\n  FRT /128 TICKS (BUDGET 3507/FRAME)\n\n"
     "  FRAMES  STEP/F   MAX  CONV/F VIDEO/F OVER  VB\n"),
    "   360    1234  2345    456    789    1  361\n",
    "  C0", " 1", " 2", " 3", " 4", " 20D29C91", " OK", "\n",
    "\x1B[1;31m  WRAM 20D29C91 DONE\x1B[0m\n",
    "  ALL OK\n",
};

static unsigned step_of(unsigned f) { return (f * 37u) % 4000u + 100u; }
static unsigned convert_of(unsigned f) { return f % 7u == 0u ? 65535u : (f * 13u) % 3000u; }
static unsigned vblanks_of(unsigned f) { return 1u + f % 3u; }

static uint32_t
build(uint32_t cap, unsigned frames, int buckets, int *truncated)
{
    card_bench_t t;
    memset(buf, 0x55, sizeof(buf));
    assert(card_bench_begin(&t, buf, cap, "SOR1-T2 PORT_BENCH,BENCH_CARD"));
    for (unsigned i = 0; i < sizeof(k_screen) / sizeof(k_screen[0]); i++) {
        card_bench_screen(&t, k_screen[i], (uint32_t)strlen(k_screen[i]));
    }
    for (unsigned f = 1; f <= frames; f++) {
        card_bench_frame(&t, f, step_of(f), convert_of(f), vblanks_of(f));
    }
    if (buckets) {
        for (unsigned b = 0; b < BUCKETS; b++) {
            if (b % 3u == 0u) {
                card_bench_bucket(&t, 0x06004000u + (b << 6), b * 11u + 1u);
            }
        }
    }
    const uint32_t size = card_bench_end(&t);
    *truncated = t.truncated;
    assert(size != 0u && size <= cap);
    /* Nothing is written past the size. */
    for (uint32_t i = size; i < sizeof(buf); i++) {
        assert(buf[i] == 0x55);
    }
    return size;
}

static void
save(const char *dir, const char *name, uint32_t size)
{
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", dir, name);
    FILE *out = fopen(path, "wb");
    assert(out != NULL);
    assert(fwrite(buf, 1, size, out) == size);
    assert(fclose(out) == 0);
}

int
main(int argc, char **argv)
{
    assert(argc == 2);
    int truncated;

    /* The exact bench's frame count, with a histogram: fits. */
    uint32_t size = build(CAP, 2580, 1, &truncated);
    assert(!truncated);
    save(argv[1], "full.txt", size);

    /* A small buffer: F lines stop, TRUNCATED, still sealed. */
    size = build(4096, 2580, 1, &truncated);
    assert(truncated);
    assert(memcmp(buf + size - 13 - 10, "TRUNCATED\n", 10) == 0);
    save(argv[1], "small.txt", size);

    /* A full 64 KiB buffer overflowed by F lines alone. */
    size = build(CAP, 9000, 1, &truncated);
    assert(truncated);
    assert(size > CAP - 64u);
    save(argv[1], "over.txt", size);

    /* The histogram is what overflows: all frames, some buckets. */
    /* Room for the body without buckets, the reserve (24) and about 5 H lines. */
    size = build(CAP, 30, 0, &truncated);
    size = build(size - 13u + 24u + 5u * 16u, 30, 1, &truncated);
    save(argv[1], truncated ? "hist_cut.txt" : "hist_cut_failed.txt", size);
    assert(truncated);

    /* No frames, no histogram. */
    size = build(CAP, 0, 0, &truncated);
    assert(!truncated);
    save(argv[1], "empty.txt", size);

    /* A buffer too small for line 1 and the reserve: begin refuses it. */
    card_bench_t t;
    assert(!card_bench_begin(&t, buf, 20, "SOR1-T2 PORT_BENCH"));
    assert(card_bench_end(&t) == 0u);
    return 0;
}
