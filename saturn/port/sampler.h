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

#ifdef BENCH_SAMPLE_SPIKE
/*
 * BENCH_SAMPLE_SPIKE=N (EXP-0071): the handler puts each sample's program
 * counter in a per-frame buffer instead of the histogram; the benchmark
 * clears it before each frame and, when the frame's step plus presentation
 * took more than N FRT/128 ticks, adds its samples to the histogram and to a
 * Low WRAM histogram of 1 KiB buckets of 0x00229000-0x00300000 (cold
 * translated code) at SAMPLER_LOW_HIST_ADDR, then counts the frame. Samples taken while waiting for
 * the display still go to the WAIT bucket of every frame.
 */
enum {
    SAMPLER_SPIKE_CAP = 256,                  /* samples kept per frame */
    SAMPLER_LOW_SHIFT = 10,
    SAMPLER_LOW_BASE = 0x00229000,            /* the cold code's Low WRAM, to 0x00300000 */
    SAMPLER_LOW_BUCKETS = (0x00300000 - SAMPLER_LOW_BASE) >> SAMPLER_LOW_SHIFT
};
#define SAMPLER_LOW_HIST_ADDR (SAMPLER_HIST_ADDR + 0x8800UL) /* uint16_t[860], then 3 uint32_t */
#undef SAMPLER_LOW_END
#define SAMPLER_LOW_END (SAMPLER_LOW_HIST_ADDR + 2UL * SAMPLER_LOW_BUCKETS + 12UL)
void sampler_spike_reset(void);
void sampler_spike_keep(void);
#endif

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
