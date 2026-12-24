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

/*
 * The cartridge bytes the last lookup found: [s_hit_lo, s_hit_hi) at
 * s_hit. Loops that read a table a few bytes at a time (a stage's tile map
 * drawn at an area change) then skip the search, which cost them half
 * their time (research/m2.3-video.md). Every entry these packs give is raw
 * cartridge bytes (the LZ packs are not searched here), so any address in
 * the range reads what a search would return. Forgotten when a pack opens
 * or closes.
 */
static uint32_t s_hit_lo, s_hit_hi;
static const uint8_t *s_hit;
#ifdef SOR2_DATA_TWO_HITS
/* The launcher's Sound Room (saturn/disc/Makefile): also the range found before
 * that one. The sound driver goes to and fro between a song's data and its own
 * tables, 239 searches in the longest tick (research/m1.3-sound.md). The games are
 * built without it. */
static struct { uint32_t lo, hi; const uint8_t *p; } s_old;
static void forget_hit(void) { s_hit_lo = s_hit_hi = s_old.lo = s_old.hi = 0u; }
#else
static void forget_hit(void) { s_hit_lo = s_hit_hi = 0u; }
#endif

sat_spak_result_t sor2_open_core(const void *blob, uint32_t size) {
    const sat_spak_result_t r = sat_spak_open(&g_sor2_core, blob, size);
    forget_hit();
    if (r == SAT_SPAK_OK) {
        for (uint32_t p = 0; p <= PAGES; p++) {
            s_page_first[p] = (uint16_t)sat_spak_lower_bound(&g_sor2_core, p << PAGE_SHIFT);
        }
    }
    return r;
}

/*
 * The other packs the current stage has loaded (its STGn, COMMON, OBJn and
 * player packs; host parity opens every LZ pack): cartridge bytes outside CORE_US.PAK, such as the LZ
 * streams $0030C0 unpacks. Searched after the core, whole index each; the
 * loader opens them when the stage loads and closes them all before the
 * next (sor2_close_packs).
 */
#ifndef SOR2_MAX_PACKS
#define SOR2_MAX_PACKS 16u /* the host's whole-campaign run opens every pack (more) */
#endif
enum { MAX_PACKS = SOR2_MAX_PACKS };
static sat_spak_t s_packs[MAX_PACKS];
static uint32_t s_pack_count;

sat_spak_result_t sor2_open_pack(const void *blob, uint32_t size) {
    if (s_pack_count == MAX_PACKS) return SAT_SPAK_BAD_HEADER; /* no room */
    forget_hit();
    const sat_spak_result_t r = sat_spak_open(&s_packs[s_pack_count], blob, size);
    if (r == SAT_SPAK_OK) s_pack_count++;
    return r;
}

void sor2_close_packs(void) {
    s_pack_count = 0u;
    forget_hit();
}

void sor2_set_packs(const sat_spak_t *const *packs, uint32_t n) {
    s_pack_count = 0u;
    for (uint32_t i = 0; i < n && i < MAX_PACKS; i++) s_packs[s_pack_count++] = *packs[i];
    forget_hit();
}

/* A lookup found nothing: a platform that loads packs as the game goes
 * (sor2_residency.c) brings them up to date, and the lookup is tried again
 * when anything changed. The game can set a new stage and read its data in
 * one tick. */
__attribute__((weak)) bool sor2_pack_miss(void) { return false; }

/* The packs whose entries are LZ streams stored unpacked (tools/pack/spak.py
 * kinds: stage, common, menu, ending). */
static bool holds_lz(const sat_spak_t *pak) {
    return pak->kind == 3u || pak->kind == 4u || pak->kind == 6u || pak->kind == 7u;
}

static const uint8_t *unpacked(uint32_t addr, uint32_t *size, uint32_t *packed) {
    for (uint32_t i = 0; i < s_pack_count; i++) {
        if (!holds_lz(&s_packs[i])) continue;
        const uint8_t *p = sat_spak_entry(&s_packs[i], addr, size, packed);
        if (p != 0) return p;
    }
    return 0;
}

/* A platform's copy of one stream nearer the CPU (the Saturn's map-block
 * slot, sor2_residency.c): the same bytes, or NULL. */
__attribute__((weak)) const uint8_t *sor2_slot(uint32_t addr, uint32_t *size, uint32_t *packed) {
    (void)addr;
    (void)size;
    (void)packed;
    return 0;
}

const uint8_t *sor2_unpacked_resident(uint32_t addr, uint32_t *size, uint32_t *packed) {
    return unpacked(addr & 0x00FFFFFFu, size, packed);
}

const uint8_t *sor2_unpacked(uint32_t addr, uint32_t *size, uint32_t *packed) {
    addr &= 0x00FFFFFFu;
    const uint8_t *const s = sor2_slot(addr, size, packed);
    if (s != 0) return s;
    const uint8_t *const p = unpacked(addr, size, packed);
    return p != 0 || !sor2_pack_miss() ? p : unpacked(addr, size, packed);
}

/* The platform's fault report for an address no pack holds: the Saturn
 * build halts on its diagnostic screen; the host tests record the fault and
 * get a pointer to zeros back so the run can finish and be reported. */
const uint8_t *sor2_fault(uint32_t addr, uint32_t len);

const uint8_t *sor2_data_or_null(uint32_t addr, uint32_t len) {
    addr &= 0x00FFFFFFu;
    if (addr >= 0xFF0000u) {
        if ((addr & 0xFFFFu) + len <= SOR_GAME_WRAM_SIZE) {
            return &g_wram[addr & 0xFFFFu];
        }
    } else if (addr < CART_END) {
        if (addr >= s_hit_lo && addr < s_hit_hi && len <= s_hit_hi - addr) return s_hit + (addr - s_hit_lo);
#ifdef SOR2_DATA_TWO_HITS
        const uint32_t lo = s_old.lo, hi = s_old.hi;
        const uint8_t *const old = s_old.p;
        s_old.lo = s_hit_lo;
        s_old.hi = s_hit_hi;
        s_old.p = s_hit;
        if (addr >= lo && addr < hi && len <= hi - addr) {
            s_hit_lo = lo;
            s_hit_hi = hi;
            s_hit = old;
            return old + (addr - lo);
        }
#endif
        const uint32_t page = addr >> PAGE_SHIFT;
        const uint32_t first = s_page_first[page];
        uint32_t size;
        const uint8_t *p = sat_spak_lookup_range(&g_sor2_core, addr, &size, first != 0u ? first - 1u : 0u,
                                                 s_page_first[page + 1u]);
        if (p != 0 && len <= size) {
            s_hit_lo = addr;
            s_hit_hi = addr + size;
            s_hit = p;
            return p;
        }
        for (uint32_t i = 0; i < s_pack_count; i++) {
            if (holds_lz(&s_packs[i])) continue; /* unpacked streams are not cartridge bytes */
            p = sat_spak_lookup(&s_packs[i], addr, &size);
            if (p != 0 && len <= size) {
                s_hit_lo = addr;
                s_hit_hi = addr + size;
                s_hit = p;
                return p;
            }
        }
    }
    return 0;
}

const uint8_t *sor2_data(uint32_t addr, uint32_t len) {
    const uint8_t *p = sor2_data_or_null(addr, len);
    if (p == 0 && sor2_pack_miss()) p = sor2_data_or_null(addr, len);
    return p != 0 ? p : sor2_fault(addr, len);
}
