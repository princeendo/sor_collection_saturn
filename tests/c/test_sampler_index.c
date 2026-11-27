/*
 * The sampling profiler's bucket index (EXP-0035): 64-byte buckets over the
 * program image in High WRAM, cache-through addresses folded onto it, and
 * everything else in the OTHER bucket.
 */
#include <assert.h>
#include <stdio.h>

#include "../../saturn/port/sampler.h"

int
main(void)
{
    assert(sampler_index(0x06004000u) == 0u);
    assert(sampler_index(0x0600403Fu) == 0u);
    assert(sampler_index(0x06004040u) == 1u);
    assert(sampler_index(0x060FFFFFu) == (unsigned)SAMPLER_BUCKETS - 1u);
    assert(sampler_index(0x26004000u) == 0u); /* cache-through */
    assert(sampler_index(0x06003FFFu) == (unsigned)SAMPLER_OTHER);
    assert(sampler_index(0x06100000u) == (unsigned)SAMPLER_OTHER);
    assert(sampler_index(0x00201000u) == (unsigned)SAMPLER_OTHER);
    assert(sampler_index(0x00000F00u) == (unsigned)SAMPLER_OTHER);
    puts("test_sampler_index: ok");
    return 0;
}
