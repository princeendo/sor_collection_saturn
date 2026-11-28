#ifndef SAMPLER_H
#define SAMPLER_H

/*
 * Sampling profiler for the route benchmark (BENCH_SAMPLE=1, EXP-0035).
 * The master SH-2's FRT output compare A interrupts every
 * SAMPLER_PERIOD_TICKS FRT/128 ticks; the handler counts the interrupted
 * program counter in a 64-byte bucket of the program image, or in the
 * OTHER bucket when it lies outside it (the BIOS, Low WRAM). While the
 * benchmark only waits for the display it sets sampler_waiting, and the
 * handler counts the sample in the WAIT bucket instead. The counts are
 * saturating 16-bit words in Low WRAM. sampler.c names the buckets
 * with a function map written from the image's own symbols
 * (tools/saturn/sample_map.py). This header needs no SDK include, so the
 * host tests can use sampler_index.
 *
 * BENCH_CHAOS builds (EXP-0041, emulator runs only) run the same handler
 * through the whole route and change its period on every interrupt, 5 to 60
 * ticks from a 16-bit LFSR seeded with SAMPLER_CHAOS_SEED (sampler.c).
 */

#include <stdint.h>

enum {
    SAMPLER_PERIOD_TICKS = 37,
    SAMPLER_CHAOS_SEED = 0xACE1,              /* BENCH_CHAOS: the LFSR's first state */
    SAMPLER_BUCKET_SHIFT = 6,                 /* 64-byte buckets */
    SAMPLER_BASE = 0x06004000,
    SAMPLER_SPAN = 0x000FC000,                /* to 0x06100000 */
    SAMPLER_BUCKETS = SAMPLER_SPAN >> SAMPLER_BUCKET_SHIFT,
    SAMPLER_OTHER = SAMPLER_BUCKETS,          /* index of the "other" bucket */
    SAMPLER_WAIT = SAMPLER_BUCKETS + 1        /* samples taken while waiting */
};
#define SAMPLER_HIST_ADDR 0x00220000UL        /* uint16_t[SAMPLER_BUCKETS + 2], saturating */
/* End of the sampler's Low WRAM: the histogram, then the region totals
 * (sampler.c). Cold translated code starts above it (EXP-0066). */
#define SAMPLER_LOW_END (SAMPLER_HIST_ADDR + 0x8800UL)

/* The bucket of a program counter; cache-through addresses fold onto cached. */
static inline unsigned
sampler_index(uint32_t pc)
{
    const uint32_t offset = (pc & UINT32_C(0x1FFFFFFF)) - (uint32_t)SAMPLER_BASE;
    return offset < (uint32_t)SAMPLER_SPAN ? (unsigned)(offset >> SAMPLER_BUCKET_SHIFT)
                                           : (unsigned)SAMPLER_OTHER;
}

/* Nonzero while the benchmark only waits for the display (a byte). */
extern volatile uint8_t sampler_waiting;
#define SAMPLER_WAITING(stmt) \
    do { \
        sampler_waiting = 1u; \
        stmt; \
        sampler_waiting = 0u; \
    } while (0)

void sampler_start(void);  /* clear the histogram, arm FRT output compare A */
void sampler_stop(void);
uint32_t sampler_total(void);
uint16_t sampler_count(unsigned index);
/* Print the totals by class and the regions with the most samples. */
void sampler_report(void);

#endif
