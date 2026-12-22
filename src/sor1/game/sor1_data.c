/* Data at a 68000 address, from work RAM or the packs (sor1_game.h). */
#include "sor1_game.h"

enum { MAX_PACKS = 4, KIND_STAGE = 3 }; /* ART.PAK's kind: unpacked streams */
static sat_spak_t s_packs[MAX_PACKS];
static uint32_t s_count;

/* The raw cartridge bytes the last lookup found, so a loop over a table
 * searches once. */
static uint32_t s_hit_lo, s_hit_hi;
static const uint8_t *s_hit;

sat_spak_result_t sor1_open_core(const void *blob, uint32_t size) {
    s_count = 0u;
    s_hit_lo = s_hit_hi = 0u;
    return sor1_open_pack(blob, size);
}

sat_spak_result_t sor1_open_pack(const void *blob, uint32_t size) {
    if (s_count == MAX_PACKS) return SAT_SPAK_BAD_HEADER; /* no room */
    const sat_spak_result_t r = sat_spak_open(&s_packs[s_count], blob, size);
    if (r == SAT_SPAK_OK) s_count++;
    return r;
}

const uint8_t *sor1_unpacked(uint32_t addr, uint32_t *size, uint32_t *packed) {
    for (uint32_t i = 0; i < s_count; i++) {
        if (s_packs[i].kind != KIND_STAGE) continue;
        const uint8_t *p = sat_spak_entry(&s_packs[i], addr & 0x00FFFFFFu, size, packed);
        if (p != 0) return p;
    }
    return 0;
}

const uint8_t *sor1_data(uint32_t addr, uint32_t len) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xFF0000u) {
        return (addr & 0xFFFFu) + len <= SOR_GAME_WRAM_SIZE ? &g_wram[addr & 0xFFFFu] : sor1_fault(addr, len);
    }
    if (addr >= s_hit_lo && addr < s_hit_hi && len <= s_hit_hi - addr) return s_hit + (addr - s_hit_lo);
    for (uint32_t i = 0; i < s_count; i++) {
        uint32_t size;
        if (s_packs[i].kind == KIND_STAGE) continue; /* not cartridge bytes */
        const uint8_t *p = sat_spak_lookup(&s_packs[i], addr, &size);
        if (p != 0 && len <= size) {
            s_hit_lo = addr;
            s_hit_hi = addr + size;
            s_hit = p;
            return p;
        }
    }
    return sor1_fault(addr, len);
}
