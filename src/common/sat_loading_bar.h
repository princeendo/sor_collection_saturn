#ifndef SAT_LOADING_BAR_H
#define SAT_LOADING_BAR_H

/*
 * The loading screen's bar (M1.3-polish), without its drawing (tests/c/test_sat_loading_bar.c).
 * It moves at the drive's speed through the read that is under way and stops at that read's
 * end; the next read's start says that the last one is done. Lengths are pixels in 16.16.
 */
#include <stdint.h>

#define SAT_BAR_FRAME_KIB 5u /* 2x speed: 150 sectors a second */
/* SFX.PAK goes in pieces through Low WRAM to Sound RAM: 1.6 KiB a frame (Emulator). */
#define SAT_BAR_BANK(bytes) (3u * (bytes))
/* A program is checked, moved and started besides: 180 frames for SOR1.BIN's 63 (Emulator). */
#define SAT_BAR_PROGRAM(bytes) (5u * (bytes) / 2u)

typedef struct {
    uint32_t at, done, limit, end;
    uint32_t kib; /* of one KiB */
} sat_bar_t;

static inline void
sat_bar_begin(sat_bar_t *b, uint32_t from, uint32_t to, uint32_t bytes)
{
    const uint32_t kib = bytes >> 10;
    b->at = b->done = b->limit = from << 16;
    b->end = to << 16;
    b->kib = ((to - from) << 16) / (kib != 0u ? kib : 1u);
}

static inline void
sat_bar_read(sat_bar_t *b, uint32_t bytes)
{
    const uint32_t more = b->kib * ((bytes + 1023u) >> 10);
    b->done = b->limit;
    b->limit = more < b->end - b->limit ? b->limit + more : b->end;
}

/* A frame later; whole pixels to show. */
static inline uint32_t
sat_bar_step(sat_bar_t *b)
{
    const uint32_t done = b->done, to = b->at < done ? done : b->limit;
    const uint32_t step = b->kib * (b->at < done ? 4u * SAT_BAR_FRAME_KIB : SAT_BAR_FRAME_KIB);
    b->at = to - b->at > step ? b->at + step : to;
    return b->at >> 16;
}

#endif
