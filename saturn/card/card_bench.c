/* The route benchmark's results file (EXP-0035, Task 12b); host and Saturn. */
#include "card_bench.h"

#include "card_text.h"

/* Run once, at the end: compiled for size on the SH-2 (High WRAM is tight). */
#if defined(__GNUC__) && !defined(__clang__) && defined(__sh__)
#pragma GCC optimize ("Os")
#endif

enum {
    SEAL_LINE = 13,                    /* card_seal: "END " + 8 hex + "\n" */
    TRUNC_LINE = 10,                   /* "TRUNCATED\n" */
    RESERVE = 1 + TRUNC_LINE + SEAL_LINE, /* a line feed closing an open line, too */
    LINE_MAX = 64
};

static uint32_t
put_text(char *out, const char *text)
{
    uint32_t n = 0;
    while (text[n] != '\0') {
        out[n] = text[n];
        n++;
    }
    return n;
}

static uint32_t
put_decimal(char *out, uint32_t value)
{
    char digits[10];
    uint32_t n = 0;
    do {
        digits[n++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value != 0u);
    for (uint32_t i = 0; i < n; i++) {
        out[i] = digits[n - 1u - i];
    }
    return n;
}

static uint32_t
put_hex8(char *out, uint32_t value)
{
    for (int i = 0; i < 8; i++) {
        const uint32_t nibble = (value >> (28 - 4 * i)) & 0xFu;
        out[i] = (char)(nibble < 10u ? '0' + nibble : 'A' + (nibble - 10u));
    }
    return 8;
}

/* Add one whole line, or mark the file truncated and add nothing more. */
static void
add_line(card_bench_t *t, const char *line, uint32_t n)
{
    if (t->truncated || t->cap == 0u) {
        return;
    }
    if (t->line_open) {
        if (t->size >= t->limit) {
            t->truncated = 1;
            return;
        }
        t->buf[t->size++] = '\n';
        t->line_open = 0;
    }
    if (n > t->limit - t->size) {
        t->truncated = 1;
        return;
    }
    for (uint32_t i = 0; i < n; i++) {
        t->buf[t->size + i] = line[i];
    }
    t->size += n;
}

int
card_bench_begin(card_bench_t *t, char *buf, uint32_t cap, const char *ident)
{
    t->buf = buf;
    t->size = 0;
    t->truncated = 0;
    t->escape = 0;
    t->line_open = 0;
    uint32_t n = 6; /* "SORB1 " */
    while (ident[n - 6u] != '\0') {
        n++;
    }
    n++; /* "\n" */
    if (cap < RESERVE || n > cap - RESERVE) {
        t->cap = 0;
        t->limit = 0;
        return 0;
    }
    t->cap = cap;
    t->limit = cap - RESERVE;
    t->size = put_text(buf, "SORB1 ");
    t->size += put_text(buf + t->size, ident);
    buf[t->size++] = '\n';
    return 1;
}

void
card_bench_screen(card_bench_t *t, const char *text, uint32_t size)
{
    for (uint32_t i = 0; i < size && !t->truncated && t->cap != 0u; i++) {
        const unsigned char c = (unsigned char)text[i];
        if (t->escape == 1u) {
            t->escape = c == '[' ? 2u : 0u;
            continue;
        }
        if (t->escape == 2u) {
            if (c >= 0x40u && c <= 0x7Eu) {
                t->escape = 0; /* the final byte */
            }
            continue;
        }
        if (c == 0x1Bu) {
            t->escape = 1;
            continue;
        }
        if (c != '\n' && (c < 0x20u || c > 0x7Eu)) {
            continue;
        }
        if (t->size >= t->limit) {
            t->truncated = 1;
            return;
        }
        t->buf[t->size++] = (char)c;
        t->line_open = c != '\n';
    }
}

void
card_bench_frame(card_bench_t *t, unsigned frame, unsigned step, unsigned convert,
                 unsigned vblanks)
{
    char line[LINE_MAX];
    uint32_t n = put_text(line, "F ");
    n += put_decimal(line + n, frame);
    line[n++] = ' ';
    n += put_decimal(line + n, step);
    line[n++] = ' ';
    n += put_decimal(line + n, convert);
    line[n++] = ' ';
    n += put_decimal(line + n, vblanks);
    line[n++] = '\n';
    add_line(t, line, n);
}

void
card_bench_bucket(card_bench_t *t, uint32_t address, unsigned count)
{
    char line[LINE_MAX];
    uint32_t n = put_text(line, "H ");
    n += put_hex8(line + n, address);
    line[n++] = ' ';
    n += put_decimal(line + n, count);
    line[n++] = '\n';
    add_line(t, line, n);
}

uint32_t
card_bench_end(card_bench_t *t)
{
    if (t->cap == 0u) {
        return 0;
    }
    /* The reserve holds these: limit is cap - RESERVE. */
    if (t->line_open) {
        t->buf[t->size++] = '\n';
        t->line_open = 0;
    }
    if (t->truncated) {
        t->size += put_text(t->buf + t->size, "TRUNCATED\n");
    }
    return card_seal(t->buf, t->size, t->cap);
}
