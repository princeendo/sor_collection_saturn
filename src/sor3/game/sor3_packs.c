/*
 * The open packs: their uncompressed spans in one list for sor3_data(), and their streams.
 */
#include "sor3_packs.h"

#include <stddef.h>

#include "sat_pak.h"
#include "sor3_data.h"

enum { SPAK_ENTRY = 16, KIND_STAGE = 3 /* only such packs hold streams (pack_sor3.py) */ };

static sat_spak_t s_packs[SOR3_PACKS_MAX];
static const void *s_blobs[SOR3_PACKS_MAX]; /* NULL: free */
static sor3_span_t s_spans[SOR3_SPANS_MAX];

static uint32_t be32(const uint8_t *p) {
    return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

bool sor3_pack_open(const void *blob, uint32_t size) {
    for (uint32_t i = 0u; i < SOR3_PACKS_MAX; i++) {
        if (s_blobs[i] != NULL) continue;
        if (sat_spak_open(&s_packs[i], blob, size) != SAT_SPAK_OK) return false;
        s_blobs[i] = blob;
        return true;
    }
    return false;
}

void sor3_pack_close(const void *blob) {
    for (uint32_t i = 0u; i < SOR3_PACKS_MAX; i++) {
        if (s_blobs[i] == blob) s_blobs[i] = NULL;
    }
}

/* The packs share spans, for an enemy can have a player's art. By start, the longer first,
 * and without a span that ends no later than one before it: then starts and ends both rise,
 * and the last start at or below an address is the span that reaches furthest from it
 * (span_list() in tools/pack/sor3_budget.py). Each pack's own index is sorted. */
bool sor3_packs_ready(void) {
    uint32_t next[SOR3_PACKS_MAX] = {0u};
    uint32_t count = 0u;
    uint32_t reached = 0u;
    for (;;) {
        const uint8_t *best = NULL;
        uint32_t from = 0u;
        for (uint32_t i = 0u; i < SOR3_PACKS_MAX; i++) {
            if (s_blobs[i] == NULL || s_packs[i].kind == KIND_STAGE || next[i] == s_packs[i].count) continue;
            const uint8_t *const e = s_packs[i].index + SPAK_ENTRY * next[i];
            if (best == NULL || be32(e) < be32(best) || (be32(e) == be32(best) && be32(e + 12) > be32(best + 12))) {
                best = e;
                from = i;
            }
        }
        if (best == NULL) break;
        next[from]++;
        const uint32_t end = be32(best) + be32(best + 12);
        if (count != 0u && end <= reached) continue;
        if (count == SOR3_SPANS_MAX) return false;
        s_spans[count++] = (sor3_span_t){be32(best), be32(best + 12), s_packs[from].data + be32(best + 8)};
        reached = end;
    }
    sor3_data_open(s_spans, count);
    return true;
}

const uint8_t *sor3_pack_stream(uint32_t addr, uint32_t *size) {
    for (uint32_t i = 0u; i < SOR3_PACKS_MAX; i++) {
        if (s_blobs[i] == NULL || s_packs[i].kind != KIND_STAGE) continue;
        uint32_t packed;
        const uint8_t *const p = sat_spak_entry(&s_packs[i], addr, size, &packed);
        if (p != NULL) return p;
    }
    return NULL;
}
