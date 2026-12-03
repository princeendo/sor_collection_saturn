#include "sat_heap.h"

#include <yaul.h>
#include <mm/mm_stats.h>

#include "sat_diag.h"

/* yaul.x's __end (sh-elf C names gain one leading underscore). */
extern uint8_t _end[];

static void
walker(const mm_stats_walk_entry_t *e)
{
    sat_heap_stats_t *const s = (sat_heap_stats_t *)e->work;
    if (!e->used) {
        return;
    }
    s->used += (uint32_t)e->size;
    const uint32_t end = (uint32_t)e->address + (uint32_t)e->size - s->pool_start;
    if (end > s->high_water) {
        s->high_water = end;
    }
}

void
sat_heap_sample(sat_heap_stats_t *out)
{
    out->pool_start = (uint32_t)_end;
    out->high_water = 0u;
    out->used = 0u;
    mm_stats_walk(walker, out);
    sat_diag_t *const d = sat_diag();
    if (out->high_water > d->heap_high_water) {
        d->heap_high_water = out->high_water;
    }
    if (out->used > d->heap_used_max) {
        d->heap_used_max = out->used;
    }
    d->heap_pool_start = out->pool_start;
    if (out->pool_start > d->end_symbol_max) {
        d->end_symbol_max = out->pool_start;
    }
}
