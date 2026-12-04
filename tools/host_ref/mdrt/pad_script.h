/*
 * Two-player input script (master plan §5.2, M2.2a): spans of
 * `<ticks>:<p1>/<p2>`, buttons from `SABCXYZMUDLR` or `-` for none. A span
 * with no `/` leaves player 2 idle, so the one-player spans of the existing
 * routes stay valid. In a file, spans are separated by any white space and
 * `#` starts a comment to the end of the line (tools/saturn/pad_script.py
 * reads the same files for the Saturn scripted-pad hook).
 *
 * Header-only, host-only: run_mdrt.c, bot_server.c and
 * tools/genesis/step_core.c include it. A button set is a bit mask in
 * PAD_SCRIPT_LETTERS order (bit 0 = S); each reader maps it to its pad.
 */
#ifndef PAD_SCRIPT_H
#define PAD_SCRIPT_H

#include <errno.h>
#include <limits.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAD_SCRIPT_LETTERS "SABCXYZMUDLR"

enum {
    PAD_S = 1u << 0, PAD_A = 1u << 1, PAD_B = 1u << 2, PAD_C = 1u << 3,
    PAD_X = 1u << 4, PAD_Y = 1u << 5, PAD_Z = 1u << 6, PAD_M = 1u << 7,
    PAD_U = 1u << 8, PAD_D = 1u << 9, PAD_L = 1u << 10, PAD_R = 1u << 11,
    /* The letters a three-button Mega Drive pad does not have. */
    PAD_SIX_BUTTON = PAD_X | PAD_Y | PAD_Z | PAD_M,
};

typedef struct {
    unsigned ticks;
    uint16_t pad[2];
} pad_span_t;

static inline bool pad_script_buttons(const char *field, size_t len, uint16_t *out) {
    *out = 0u;
    if (len == 1u && field[0] == '-') return true;
    if (len == 0u) return false;
    for (size_t i = 0; i < len; i++) {
        const char *hit = field[i] != '\0' ? strchr(PAD_SCRIPT_LETTERS, field[i]) : NULL;
        if (hit == NULL) return false;
        const uint16_t bit = (uint16_t)(1u << (hit - PAD_SCRIPT_LETTERS));
        if ((*out & bit) != 0u) return false; /* repeated letter */
        *out |= bit;
    }
    return true;
}

/* Parse one span; false (with a message on stderr) when it is malformed. */
static inline bool pad_span_parse(const char *span, pad_span_t *out) {
    char *end = NULL;
    errno = 0;
    const unsigned long count = strtoul(span, &end, 10);
    if (*span < '0' || *span > '9' || *end != ':' || end[1] == '\0' || errno != 0 ||
        count == 0 || count > UINT_MAX / 2u) {
        fprintf(stderr, "Invalid input span: %s\n", span);
        return false;
    }
    const char *p1 = end + 1;
    const char *slash = strchr(p1, '/');
    const size_t p1_len = slash != NULL ? (size_t)(slash - p1) : strlen(p1);
    if (!pad_script_buttons(p1, p1_len, &out->pad[0]) ||
        (slash != NULL && !pad_script_buttons(slash + 1, strlen(slash + 1), &out->pad[1]))) {
        fprintf(stderr, "Invalid pad buttons in span: %s\n", span);
        return false;
    }
    if (slash == NULL) out->pad[1] = 0u;
    out->ticks = (unsigned)count;
    return true;
}

/* Append a span to a growable array; false when out of memory. */
static inline bool pad_script_push(pad_span_t **spans, size_t *n, size_t *cap, pad_span_t span) {
    if (*n == *cap) {
        const size_t want = *cap != 0u ? 2u * *cap : 256u;
        pad_span_t *grown = realloc(*spans, want * sizeof(**spans));
        if (grown == NULL) {
            fputs("Out of memory reading the input script\n", stderr);
            return false;
        }
        *spans = grown;
        *cap = want;
    }
    (*spans)[(*n)++] = span;
    return true;
}

/* Read every span of a script file and append them; false on any error. */
static inline bool pad_script_load(const char *path, pad_span_t **spans, size_t *n, size_t *cap) {
    FILE *fp = fopen(path, "r");
    if (fp == NULL) {
        perror(path);
        return false;
    }
    char token[256];
    size_t len = 0u;
    bool comment = false;
    bool ok = true;
    for (int c = fgetc(fp);; c = fgetc(fp)) {
        const bool space = c == EOF || c == ' ' || c == '\t' || c == '\n' || c == '\r';
        if (c == '\n') comment = false;
        if (!comment && c == '#') comment = true;
        if (comment || space) {
            if (len != 0u) {
                token[len] = '\0';
                pad_span_t span;
                if (!pad_span_parse(token, &span) || !pad_script_push(spans, n, cap, span)) {
                    ok = false;
                    break;
                }
                len = 0u;
            }
            if (c == EOF) break;
            continue;
        }
        if (len + 1u >= sizeof(token)) {
            fprintf(stderr, "%s: span too long\n", path);
            ok = false;
            break;
        }
        token[len++] = (char)c;
    }
    fclose(fp);
    return ok;
}

#endif
