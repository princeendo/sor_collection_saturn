/*
 * Data at a 68000 address (sor2_game.h): work RAM, or the cartridge bytes
 * CORE_US.PAK holds. Shared by the Saturn build and the host parity tests,
 * which open the same pack.
 */
#include "sat_pak.h"
#include "sor2_game.h"

/* CORE_US.PAK, opened in g_core_pak by the loader (or the host test)
 * through sor2_open_core. */
sat_spak_t g_sor2_core;

/*
 * Where to look: s_page_first[p] is the first index entry whose cartridge
 * address is at or above page p (4 KiB). The entry holding an address in
 * page p is one of [s_page_first[p] - 1, s_page_first[p + 1]), a few
 * entries, so a lookup searches those instead of all 1,230 (a search of the
 * whole index cost about as much as the routine that asked;
 * research/m2.2b-sor2-slice.md).
 */
enum { PAGE_SHIFT = 12u, CART_END = 0x400000u, PAGES = CART_END >> PAGE_SHIFT };
static uint16_t s_page_first[PAGES + 1u];

sat_spak_result_t sor2_open_core(const void *blob, uint32_t size) {
    const sat_spak_result_t r = sat_spak_open(&g_sor2_core, blob, size);
    if (r == SAT_SPAK_OK) {
        for (uint32_t p = 0; p <= PAGES; p++) {
            s_page_first[p] = (uint16_t)sat_spak_lower_bound(&g_sor2_core, p << PAGE_SHIFT);
        }
    }
    return r;
}

/* The platform's fault report for an address no pack holds: the Saturn
 * build halts on its diagnostic screen; the host tests record the fault and
 * get a pointer to zeros back so the run can finish and be reported. */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

const uint8_t *sor2_data(uint32_t addr, uint32_t len) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xFF0000u) {
        if ((addr & 0xFFFFu) + len <= SOR_GAME_WRAM_SIZE) {
            return &g_wram[addr & 0xFFFFu];
        }
    } else if (addr < CART_END) {
        const uint32_t page = addr >> PAGE_SHIFT;
        const uint32_t first = s_page_first[page];
        uint32_t size;
        const uint8_t *p = sat_spak_lookup_range(&g_sor2_core, addr, &size, first != 0u ? first - 1u : 0u,
                                                 s_page_first[page + 1u]);
        if (p != 0 && len <= size) {
            return p;
        }
    }
    return sor2_fault(addr, len);
}
