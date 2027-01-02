/*
 * The tests, page table and last span of src/sor2/game/sor2_data.c, with a faster
 * search: one aligned longword a step from entries of 12 bytes, not SoR2's
 * sat_spak_lookup_range, which is too slow here (research/m4.2b-speed.md, section 4).
 */
#include "sor3_data.h"

enum { PAGE_SHIFT = 12u, CART_END = 0x400000u, PAGES = CART_END >> PAGE_SHIFT, WRAM_BYTES = 0x10000u };

static const sor3_span_t *s_spans;
/* s_page_first[p] is the first entry that starts at or above page p. */
static uint16_t s_page_first[PAGES + 1u];
/* The last span found: cartridge addresses [s_hit_lo, s_hit_hi), at s_hit. */
static uint32_t s_hit_lo, s_hit_hi;
static const uint8_t *s_hit;

void sor3_data_forget(void) { s_hit_lo = s_hit_hi = 0u; }

void sor3_data_open(const sor3_span_t *spans, uint32_t count) {
    s_spans = spans;
    uint32_t i = 0u;
    for (uint32_t p = 0u; p <= PAGES; p++) {
        while (i < count && spans[i].address < p << PAGE_SHIFT) i++;
        s_page_first[p] = (uint16_t)i;
    }
    sor3_data_forget();
}

const uint8_t *sor3_data(uint32_t addr, uint32_t len) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xFF0000u) {
        if ((addr & 0xFFFFu) + len <= WRAM_BYTES) return &g_wram[addr & 0xFFFFu];
    } else if (addr < CART_END) {
        if (addr >= s_hit_lo && addr < s_hit_hi && len <= s_hit_hi - addr) return s_hit + (addr - s_hit_lo);
        const uint32_t page = addr >> PAGE_SHIFT;
        /* The span can start in a page before: the entry before the page's first. */
        uint32_t first = s_page_first[page];
        if (first != 0u) first--;
        uint32_t lo = first;
        uint32_t hi = s_page_first[page + 1u];
        while (lo < hi) {
            const uint32_t mid = (lo + hi) >> 1;
            if (s_spans[mid].address <= addr) {
                lo = mid + 1u;
            } else {
                hi = mid;
            }
        }
        if (lo != first) {
            const sor3_span_t *const span = &s_spans[lo - 1u];
            const uint32_t start = span->address;
            const uint32_t end = start + span->size;
            if (addr < end && len <= end - addr) {
                s_hit_lo = start;
                s_hit_hi = end;
                s_hit = span->where;
                return span->where + (addr - start);
            }
        }
    }
    return sor3_data_missing(addr, len);
}
