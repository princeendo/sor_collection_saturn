#ifndef SAT_HEAP_H
#define SAT_HEAP_H

#include <stdint.h>

/* libyaul's user malloc pool (__end .. 0x06100000): walk it with mm_stats
 * and fold the high-water mark into the run evidence (§3.2, M0.2). */
typedef struct {
    uint32_t pool_start;  /* __end */
    uint32_t high_water;  /* bytes from the pool start to the end of the highest used block */
    uint32_t used;        /* bytes in used blocks */
} sat_heap_stats_t;

void sat_heap_sample(sat_heap_stats_t *out);

#endif
