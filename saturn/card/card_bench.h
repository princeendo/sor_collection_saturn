/*
 * The route benchmark's results file (EXP-0035, Task 12b): the text that a
 * BENCH_CARD=1 image writes with card_write_new("SORB", ...). This header
 * compiles on the host: it includes no Yaul header
 * (tests/c/test_card_bench.c, tests/unit/test_card_bench.py).
 *
 * The file, as tools/saturn/card_result.py reads it:
 *   SORB1 <image name> <flags>
 *   the report's lines as drawn on screen (escape sequences removed)
 *   F <frame> <step> <convert> <vblanks>      one per frame, decimal
 *   H <address hex> <count>                   one per non-empty bucket
 *   TRUNCATED                                 only if F or H lines were left out
 *   END <crc32>                               card_seal
 *
 * Every add is whole-line: a line that would not fit is left out, the file is
 * marked truncated and nothing more is added. Room for the TRUNCATED line and
 * the end line is kept from the start, so the file is always sealed.
 */
#ifndef CARD_BENCH_H
#define CARD_BENCH_H

#include <stdint.h>

typedef struct {
    char *buf;
    uint32_t size;      /* bytes so far */
    uint32_t limit;     /* the last byte F, H and report lines may use */
    uint32_t cap;
    uint8_t truncated;  /* a line was left out */
    uint8_t escape;     /* screen text: 0 plain, 1 after ESC, 2 inside ESC [ */
    uint8_t line_open;  /* screen text: a report line has no line feed yet */
} card_bench_t;

/*
 * Start a file in buf (cap bytes) with line 1, "SORB1 " + ident. Returns 0,
 * and leaves a state whose card_bench_end returns 0, if cap cannot hold line 1
 * and the reserve for the last lines.
 */
int card_bench_begin(card_bench_t *t, char *buf, uint32_t cap, const char *ident);

/* Screen text as printed: escape sequences (ESC [ ... final byte) and control
 * characters other than line feed are dropped; pieces of a line may come in
 * separate calls. */
void card_bench_screen(card_bench_t *t, const char *text, uint32_t size);

void card_bench_frame(card_bench_t *t, unsigned frame, unsigned step, unsigned convert,
                      unsigned vblanks);

/* address: the bucket's start address (8 uppercase hex digits). */
void card_bench_bucket(card_bench_t *t, uint32_t address, unsigned count);

/* Close an open report line, add TRUNCATED if needed and seal; returns the
 * file's size, or 0 after a refused begin. */
uint32_t card_bench_end(card_bench_t *t);

#endif
