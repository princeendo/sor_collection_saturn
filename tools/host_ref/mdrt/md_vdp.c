#include "md_vdp.h"

#include <string.h>

#ifdef MDRT_TRACE_HOOK
void (*mdrt_trace_dma)(uint32_t src, uint32_t bytes, uint8_t code, uint16_t dst);
#endif

/*
 * Single-bit masks by bit number: the SH-2 has no variable shift
 * instruction, so `1u << n` is a library call there (EXP-0025).
 */
static const uint32_t k_bit32[32] = {
    0x00000001u, 0x00000002u, 0x00000004u, 0x00000008u,
    0x00000010u, 0x00000020u, 0x00000040u, 0x00000080u,
    0x00000100u, 0x00000200u, 0x00000400u, 0x00000800u,
    0x00001000u, 0x00002000u, 0x00004000u, 0x00008000u,
    0x00010000u, 0x00020000u, 0x00040000u, 0x00080000u,
    0x00100000u, 0x00200000u, 0x00400000u, 0x00800000u,
    0x01000000u, 0x02000000u, 0x04000000u, 0x08000000u,
    0x10000000u, 0x20000000u, 0x40000000u, 0x80000000u,
};

#if defined(__GNUC__) || defined(__clang__)
typedef uint16_t __attribute__((__may_alias__)) vdp_u16_alias_t;
typedef uint32_t __attribute__((__may_alias__)) vdp_u32_alias_t;
#endif

/*
 * Copy whole 16-bit words between distinct buffers, in bus byte order;
 * returns whether any byte changed. A word is stored only when it differs
 * (EXP-0077: most DMA rewrites tables with the same contents, and every
 * SH-2 store goes through to memory).
 */
static inline bool vdp_copy_words(uint8_t *dst, const uint8_t *src, uint32_t words) {
    uint32_t diff = 0u;
#if defined(__GNUC__) || defined(__clang__)
    if ((((uintptr_t)dst | (uintptr_t)src) & 3u) == 0u) {
        const vdp_u32_alias_t *s32 = (const vdp_u32_alias_t *)(const void *)src;
        vdp_u32_alias_t *d32 = (vdp_u32_alias_t *)(void *)dst;
        const uint32_t n32 = words >> 1;
        for (uint32_t i = 0; i < n32; i++) {
            const uint32_t v = s32[i];
            const uint32_t d = d32[i] ^ v;
            if (d != 0u) {
                diff |= d;
                d32[i] = v;
            }
        }
        if ((words & 1u) != 0u) {
            const uint16_t v16 = ((const vdp_u16_alias_t *)(const void *)(s32 + n32))[0];
            vdp_u16_alias_t *const d16 = (vdp_u16_alias_t *)(void *)(d32 + n32);
            diff |= (uint32_t)(d16[0] ^ v16);
            d16[0] = v16;
        }
        return diff != 0u;
    }
    if ((((uintptr_t)dst | (uintptr_t)src) & 1u) == 0u) {
        const vdp_u16_alias_t *s = (const vdp_u16_alias_t *)(const void *)src;
        vdp_u16_alias_t *d = (vdp_u16_alias_t *)(void *)dst;
        for (uint32_t i = 0; i < words; i++) {
            const uint16_t v = s[i];
            if (d[i] != v) {
                diff = 1u;
                d[i] = v;
            }
        }
        return diff != 0u;
    }
#endif
    for (uint32_t i = 0; i < 2u * words; i++) {
        diff |= (uint32_t)(dst[i] ^ src[i]);
        dst[i] = src[i];
    }
    return diff != 0u;
}

/* A tile's stored bytes changed: convert it again, and it is no longer
 * known to hold one fill byte. */
static inline void vdp_tile_changed(md_vdp_t *vdp, uint32_t addr) {
    const uint32_t word = addr >> 10;
    const uint32_t mask = k_bit32[(addr >> 5) & 31u];
    vdp->dirty_tiles[word] |= mask;
    vdp->mixed_tiles[word] |= mask;
}

/*
 * Bookkeeping for a VRAM word write. dirty_tiles and sat_dirty tell a video
 * back end what to convert again, so they are set only when the stored
 * bytes (or the sprite table cache) really changed: games rewrite status
 * bars and the sprite table with the same contents every frame (EXP-0025).
 * The sprite table cache itself follows every write inside the table.
 */
static void vdp_mark_vram_word(md_vdp_t *vdp, uint16_t even_addr, bool changed) {
    uint16_t satb = md_vdp_satb(vdp);
    uint16_t sat_size = (vdp->reg[12] & 0x01u) ? 0x400u : 0x200u;

    if (changed) {
        vdp_tile_changed(vdp, even_addr);
    }
    if (even_addr >= satb && (uint32_t)even_addr < (uint32_t)satb + sat_size) {
        uint16_t sat_idx = (uint16_t)((even_addr - satb) >> 1);
        uint16_t word =
            (uint16_t)(((uint16_t)vdp->vram[even_addr] << 8) | vdp->vram[even_addr + 1u]);
        if (vdp->sat[sat_idx] != word) {
            vdp->sat[sat_idx] = word;
            vdp->sat_dirty = true;
        }
    }
}

/* A data port word offered to the take hook (EXP-0098): true when taken. */
static inline bool vdp_take_word(md_vdp_t *vdp, unsigned target, uint16_t addr, uint16_t val) {
    if (vdp->take == NULL ||
        (target == MD_VDP_TAKE_VRAM && (addr < vdp->take_lo || addr >= vdp->take_hi))) {
        return false;
    }
    const uint8_t w[2] = { (uint8_t)(val >> 8), (uint8_t)val };
    return vdp->take(vdp->take_ctx, target, addr, w, 2u);
}

static void vdp_write_target16(md_vdp_t *vdp, uint16_t val) {
    switch (vdp->code & 0x0Fu) {
        case 0x01u: {
            uint16_t even = vdp->addr & 0xFFFEu;
            uint16_t stored = (vdp->addr & 1u)
                                  ? (uint16_t)(((val & 0xFFu) << 8) | (val >> 8))
                                  : val;
            if (vdp_take_word(vdp, MD_VDP_TAKE_VRAM, even, stored)) {
                break;
            }
            bool changed;
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && \
    (defined(__GNUC__) || defined(__clang__))
            if (((uintptr_t)(vdp->vram + even) & 1u) == 0u) {
                vdp_u16_alias_t *const p = (vdp_u16_alias_t *)(void *)(vdp->vram + even);
                changed = *p != stored;
                *p = stored;
            } else
#endif
            {
                const uint8_t hi = (uint8_t)(stored >> 8);
                const uint8_t lo = (uint8_t)(stored & 0xFFu);
                changed = vdp->vram[even] != hi || vdp->vram[even + 1u] != lo;
                vdp->vram[even] = hi;
                vdp->vram[even + 1u] = lo;
            }
            vdp_mark_vram_word(vdp, even, changed);
            break;
        }
        case 0x03u: {
            const uint16_t idx = (vdp->addr >> 1) & 0x3Fu;
            if (vdp_take_word(vdp, MD_VDP_TAKE_CRAM, (uint16_t)(idx * 2u), val)) {
                break;
            }
            const uint16_t color = val & 0x0EEEu;
            if (vdp->cram[idx] != color) {
                vdp->cram[idx] = color;
                vdp->cram_dirty = true;
            }
            break;
        }
        case 0x05u: {
            uint16_t idx = (vdp->addr >> 1) & 0x3Fu;
            if (vdp_take_word(vdp, MD_VDP_TAKE_VSRAM, (uint16_t)(idx * 2u), val)) {
                break;
            }
            if (idx < 40u) {
                vdp->vsram[idx] = val & 0x07FFu;
            }
            break;
        }
        default:
            break;
    }
}

/* VRAM bytes stored without being offered, reported to the take hook
 * (MD_VDP_TAKE_STORED, EXP-0099), in runs that do not wrap. */
static void vdp_stored(md_vdp_t *vdp, uint32_t addr, uint32_t bytes) {
    if (vdp->take == NULL) {
        return;
    }
    addr &= 0xFFFFu;
    while (bytes != 0u) {
        uint32_t run = 0x10000u - addr;
        if (run > bytes) {
            run = bytes;
        }
        if (addr < vdp->take_hi && addr + run > vdp->take_lo) {
            (void)vdp->take(vdp->take_ctx, MD_VDP_TAKE_STORED, (uint16_t)addr, vdp->vram + addr, run);
        }
        bytes -= run;
        addr = (addr + run) & 0xFFFFu;
    }
}

static void vdp_copy_tiles(md_vdp_t *vdp, uint32_t addr, uint32_t end, const uint8_t *from) {
    uint8_t *vram = vdp->vram;
    /* One 32-byte dirty unit at a time, marking those that change. */
    uint32_t at = addr;
    while (at < end) {
        uint32_t stop = (at | 31u) + 1u;
        if (stop > end) {
            stop = end;
        }
        if (vdp_copy_words(vram + at, from + (at - addr), (stop - at) >> 1)) {
            vdp_tile_changed(vdp, at);
        }
        at = stop;
    }
}

static void vdp_sync_sat_range(md_vdp_t *vdp, uint32_t addr, uint32_t end,
                               uint32_t satb, uint32_t sat_end) {
    if (end <= satb || addr >= sat_end) {
        return;
    }
    const uint32_t sat_lo = (addr > satb) ? addr : satb;
    const uint32_t sat_hi = (end < sat_end) ? end : sat_end;
    /* Local pointers and flag: a store to the cache may alias VRAM bytes,
     * which made the compiler recompute both each word (EXP-0077). */
    const uint8_t *v = vdp->vram + sat_lo;
    const uint8_t *const v_end = vdp->vram + sat_hi;
    uint16_t *s = &vdp->sat[(sat_lo - satb) >> 1];
    bool dirty = false;
    for (; v < v_end; v += 2, s++) {
        const uint16_t word = (uint16_t)(((uint16_t)v[0] << 8) | v[1]);
        if (*s != word) {
            *s = word;
            dirty = true;
        }
    }
    if (dirty) {
        vdp->sat_dirty = true;
    }
}

/*
 * Bus-order bytes stored into VRAM without offering them to the take hook,
 * with a DMA run's bookkeeping (EXP-0099: a renderer writing a claimed
 * table back when the game moves it). Wraps at 64 KiB.
 */
void md_vdp_store_vram(md_vdp_t *vdp, uint16_t addr, const uint8_t *src, uint32_t bytes) {
    const uint32_t satb = md_vdp_satb(vdp);
    const uint32_t sat_end = satb + ((vdp->reg[12] & 0x01u) ? 0x400u : 0x200u);
    uint32_t at = addr & 0xFFFEu;
    uint32_t left = bytes & ~1u;
    while (left != 0u) {
        uint32_t run = 0x10000u - at;
        if (run > left) {
            run = left;
        }
        vdp_copy_tiles(vdp, at, at + run, src);
        vdp_sync_sat_range(vdp, at, at + run, satb, sat_end);
        src += run;
        left -= run;
        at = (at + run) & 0xFFFFu;
    }
}

/* Blank-display port burst from a nonaliasing buffer in bus byte order. */
bool md_vdp_write_stream(md_vdp_t *vdp, const uint8_t *from, uint32_t bytes) {
    const uint32_t addr = vdp->addr;
    if (vdp->reg[15] != 2u || (addr & 1u) || bytes > MD_VRAM_SIZE - addr ||
        vdp->dma_fill_pending || (vdp->code & 0x0fu) != 1u || !bytes || (bytes & 1u)) {
        return false;
    }
    const uint32_t end = addr + bytes;
    const uint32_t satb = md_vdp_satb(vdp);
    vdp_copy_tiles(vdp, addr, end, from);
    vdp_sync_sat_range(vdp, addr, end, satb, satb + (vdp->reg[12] & 1u ? 0x400u : 0x200u));
    vdp_stored(vdp, addr, bytes);
    vdp->pending = false;
    vdp->addr = (uint16_t)end;
    return true;
}

static void vdp_run_dma_68k(md_vdp_t *vdp) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint32_t base = ((uint32_t)(vdp->reg[23] & 0x7Fu)) << 17;
    uint32_t src_lo = (((uint32_t)vdp->reg[22] << 8) | vdp->reg[21]) << 1;

    if (len == 0u) {
        len = 0x10000u;
    }
#ifdef MDRT_TRACE_HOOK
    if (mdrt_trace_dma != NULL) {
        mdrt_trace_dma(base | src_lo, 2u * len, vdp->code, vdp->addr);
    }
#endif
    vdp->dma_started = true;
    vdp->dma_started_type = ((vdp->code & 0x06u) != 0u) ? 0u : 1u;
    vdp->dma_started_len = len;

    if ((vdp->code & 0x0Fu) == 0x01u && vdp->reg[15] == 2u && (vdp->addr & 1u) == 0u &&
        ((base >= 0xE00000u && vdp->dma_wram != NULL) ||
         (base < 0x400000u && vdp->dma_rom != NULL))) {
        /*
         * VRAM from ROM or work RAM in word steps: the same result as the
         * loop below, moved in runs that wrap in neither the source window,
         * the source memory nor VRAM (EXP-0023, EXP-0025).
         */
        const bool from_wram = base >= 0xE00000u;
        const uint8_t *rom = vdp->dma_rom;
        const uint32_t rom_size = vdp->dma_rom_size;
        const uint32_t satb = md_vdp_satb(vdp);
        const uint32_t sat_end = satb + ((vdp->reg[12] & 0x01u) ? 0x400u : 0x200u);
        uint8_t *vram = vdp->vram;
        uint32_t addr = vdp->addr;
        uint32_t left = len;
        while (left != 0u) {
            const uint32_t src = base | src_lo;
            uint32_t run = left;
            if (run > ((0x20000u - src_lo) >> 1)) {
                run = (0x20000u - src_lo) >> 1;
            }
            if (run > ((0x10000u - addr) >> 1)) {
                run = (0x10000u - addr) >> 1;
            }
            const uint8_t *from = NULL;
            if (from_wram) {
                const uint32_t off = src & 0xFFFEu;
                if (run > ((0x10000u - off) >> 1)) {
                    run = (0x10000u - off) >> 1;
                }
                from = vdp->dma_wram + off;
            } else if (src + 1u < rom_size) {
                if (run > ((rom_size - src) >> 1)) {
                    run = (rom_size - src) >> 1;
                }
                from = rom + src;
            } else {
                /* Past the end of the cartridge: open bus reads as 0xFF. */
                run = 1u;
            }
            const uint32_t end = addr + 2u * run;
            if (from != NULL && from_wram && vdp->take != NULL && addr < vdp->take_hi &&
                end > vdp->take_lo &&
                vdp->take(vdp->take_ctx, MD_VDP_TAKE_VRAM, (uint16_t)addr, from, 2u * run)) {
                /* Taken (EXP-0098): not stored, so no tile or sprite cache changes. */
            } else if (from != NULL) {
                vdp_copy_tiles(vdp, addr, end, from);
                vdp_sync_sat_range(vdp, addr, end, satb, sat_end);
                if (!from_wram) {
                    /* Not offered (a work RAM run was, and kept its overlap). */
                    vdp_stored(vdp, addr, 2u * run);
                }
            } else {
                const uint8_t hi = (src < rom_size) ? rom[src] : 0xFFu;
                if (vram[addr] != hi || vram[addr + 1u] != 0xFFu) {
                    vdp_tile_changed(vdp, addr);
                }
                vram[addr] = hi;
                vram[addr + 1u] = 0xFFu;
                vdp_sync_sat_range(vdp, addr, end, satb, sat_end);
                vdp_stored(vdp, addr, 2u);
            }
            addr = end & 0xFFFFu;
            src_lo = (src_lo + 2u * run) & 0x1FFFEu;
            left -= run;
        }
        vdp->addr = (uint16_t)addr;
        vdp->dma_bytes_total += 2u * (uint64_t)len;
        vdp->reg[19] = 0u;
        vdp->reg[20] = 0u;
        vdp->reg[21] = (uint8_t)((src_lo >> 1) & 0xFFu);
        vdp->reg[22] = (uint8_t)((src_lo >> 9) & 0xFFu);
        vdp->code &= 0x0Fu;
        return;
    }

    if ((vdp->code & 0x0Fu) == 0x03u && vdp->reg[15] == 2u && base >= 0xE00000u &&
        vdp->dma_wram != NULL) {
        /*
         * Colour RAM from work RAM in word steps (a palette upload): the
         * same result as the loop below without a bus read per word
         * (EXP-0050). Work RAM repeats every 64 KiB.
         */
        const uint8_t *wram = vdp->dma_wram;
        uint32_t addr = vdp->addr;
        const uint32_t whole_off = src_lo & 0xFFFEu;
        const uint32_t total = len;
        if (vdp->take != NULL && (src_lo & 0x1FFFEu) + 2u * len <= 0x20000u &&
            whole_off + 2u * len <= 0x10000u && (addr & 0x7Fu) + 2u * len <= 0x80u &&
            vdp->take(vdp->take_ctx, MD_VDP_TAKE_CRAM, (uint16_t)(addr & 0x7Fu), wram + whole_off,
                      2u * len)) {
            /* Taken whole (EXP-0099): the loop's end state without its stores. */
            addr = (addr + 2u * len) & 0xFFFFu;
            src_lo = (src_lo + 2u * len) & 0x1FFFEu;
            len = 0u;
        }
        for (uint32_t i = 0; i < len; i++) {
            const uint32_t off = src_lo & 0xFFFEu;
            const uint16_t raw = (uint16_t)(((uint16_t)wram[off] << 8) | wram[off + 1u]);
            const uint16_t color = raw & 0x0EEEu;
            const uint32_t idx = (addr >> 1) & 0x3Fu;
            if (vdp_take_word(vdp, MD_VDP_TAKE_CRAM, (uint16_t)(idx * 2u), raw)) {
                /* taken word by word (EXP-0099) */
            } else if (vdp->cram[idx] != color) {
                vdp->cram[idx] = color;
                vdp->cram_dirty = true;
            }
            addr = (addr + 2u) & 0xFFFFu;
            src_lo = (src_lo + 2u) & 0x1FFFEu;
        }
        vdp->addr = (uint16_t)addr;
        vdp->dma_bytes_total += 2u * (uint64_t)total;
        vdp->reg[19] = 0u;
        vdp->reg[20] = 0u;
        vdp->reg[21] = (uint8_t)((src_lo >> 1) & 0xFFu);
        vdp->reg[22] = (uint8_t)((src_lo >> 9) & 0xFFu);
        vdp->code &= 0x0Fu;
        return;
    }

    if ((vdp->code & 0x0Fu) == 0x05u && vdp->take != NULL && vdp->reg[15] == 2u &&
        base >= 0xE00000u && vdp->dma_wram != NULL) {
        /*
         * VSRAM from work RAM offered whole to the take hook (EXP-0098) when
         * the source wraps neither the 128 KiB window nor work RAM. Taken:
         * the end state of the loop below without its stores.
         */
        const uint32_t off = src_lo & 0xFFFEu;
        if ((src_lo & 0x1FFFEu) + 2u * len <= 0x20000u && off + 2u * len <= 0x10000u &&
            vdp->take(vdp->take_ctx, MD_VDP_TAKE_VSRAM, vdp->addr, vdp->dma_wram + off, 2u * len)) {
            src_lo = (src_lo + 2u * len) & 0x1FFFEu;
            vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15] * len);
            vdp->dma_bytes_total += 2u * (uint64_t)len;
            len = 0u;
        }
    }
    for (uint32_t i = 0; i < len; i++) {
        uint32_t src_addr = base | (src_lo & 0x1FFFEu);
        uint16_t word = vdp->dma_read16 ? vdp->dma_read16(vdp->dma_ctx, src_addr) : 0u;
        src_lo = (src_lo + 2u) & 0x1FFFEu;
        vdp_write_target16(vdp, word);
        vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
        vdp->dma_bytes_total += 2u;
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->reg[21] = (uint8_t)((src_lo >> 1) & 0xFFu);
    vdp->reg[22] = (uint8_t)((src_lo >> 9) & 0xFFu);
    vdp->code &= 0x0Fu;
}

static void vdp_run_dma_copy(md_vdp_t *vdp) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint16_t src = (uint16_t)(((uint16_t)vdp->reg[22] << 8) | vdp->reg[21]);

    if (len == 0u) {
        len = 0x10000u;
    }
    vdp->dma_started = true;
    vdp->dma_started_type = 3u;
    vdp->dma_started_len = len;

    for (uint32_t i = 0; i < len; i++) {
        uint16_t dst = vdp->addr;
        const uint8_t byte = vdp->vram[src];
        const bool changed = vdp->vram[dst] != byte;
        vdp->vram[dst] = byte;
        vdp_mark_vram_word(vdp, dst & 0xFFFEu, changed);
        vdp_stored(vdp, dst & 0xFFFEu, 2u);
        src = (uint16_t)(src + 1u);
        vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->reg[21] = (uint8_t)(src & 0xFFu);
    vdp->reg[22] = (uint8_t)((src >> 8) & 0xFFu);
    vdp->dma_bytes_total += len;
    vdp->code &= 0x0Fu;
}

/* Whether all 32 tiles of a 1 KiB block are known to hold `byte`. */
static bool vdp_block_holds(const md_vdp_t *vdp, uint32_t addr, uint32_t pattern) {
    if (vdp->mixed_tiles[addr >> 10] != 0u) {
        return false;
    }
    const uint8_t *bytes = vdp->fill_byte + (addr >> 5);
    uint32_t diff = 0u;
    for (unsigned k = 0; k < 32u; k += 4u) {
        const uint32_t four = ((uint32_t)bytes[k] << 24) | ((uint32_t)bytes[k + 1u] << 16) |
                              ((uint32_t)bytes[k + 2u] << 8) | bytes[k + 3u];
        diff |= four ^ pattern;
    }
    return diff == 0u;
}

/* Each aligned pair in a unit-stride fill writes both bytes in reverse
 * order, so only the final contents of whole tiles matter; the sprite table
 * cache is brought up to date from them (EXP-0027). */
static void vdp_fill_tiles(md_vdp_t *vdp, uint8_t byte, uint32_t len) {
    const uint32_t satb = md_vdp_satb(vdp);
    const uint32_t sat_size = (vdp->reg[12] & 1u) ? 0x400u : 0x200u;
    const uint32_t pattern = UINT32_C(0x01010101) * byte;
    uint32_t addr = vdp->addr;
    const uint32_t start = addr;
    const uint32_t total = len;
    while (len != 0u) {
        if ((addr & 1023u) == 0u && len >= 1024u && vdp_block_holds(vdp, addr, pattern)) {
            /* Nothing to write, and the sprite table cache already matches. */
            addr = (addr + 1024u) & 0xFFFFu;
            len -= 1024u;
        } else if ((addr & 31u) == 0u && len >= 32u) {
            uint8_t *p = vdp->vram + addr;
            const uint32_t tile = addr >> 5;
            const uint32_t word = addr >> 10;
            const uint32_t mask = k_bit32[tile & 31u];
            bool differs;
            if ((vdp->mixed_tiles[word] & mask) == 0u) {
                /* Known contents: no need to read them. */
                differs = vdp->fill_byte[tile] != byte;
            } else {
                uint32_t diff = 0u;
#if defined(__GNUC__) || defined(__clang__)
                if (((uintptr_t)p & 3u) == 0u) {
                    vdp_u32_alias_t *words = (vdp_u32_alias_t *)(void *)p;
                    for (unsigned k = 0; k < 8u; k++) diff |= words[k] ^ pattern;
                } else
#endif
                {
                    for (unsigned k = 0; k < 32u; k++) diff |= p[k] ^ byte;
                }
                differs = diff != 0u;
                vdp->mixed_tiles[word] &= ~mask;
            }
            if (differs) {
#if defined(__GNUC__) || defined(__clang__)
                if (((uintptr_t)p & 3u) == 0u) {
                    vdp_u32_alias_t *words = (vdp_u32_alias_t *)(void *)p;
                    for (unsigned k = 0; k < 8u; k++) words[k] = pattern;
                } else
#endif
                {
                    memset(p, byte, 32u);
                }
                vdp->dirty_tiles[word] |= mask;
                if (addr - satb < sat_size) {
                    vdp_sync_sat_range(vdp, addr, addr + 32u, satb, satb + sat_size);
                }
            }
            vdp->fill_byte[tile] = byte;
            addr = (uint16_t)(addr + 32u);
            len -= 32u;
        } else {
            uint32_t dst = addr ^ 1u;
            bool changed = vdp->vram[dst] != byte;
            vdp->vram[dst] = byte;
            vdp_mark_vram_word(vdp, addr & 0xFFFEu, changed);
            addr = (uint16_t)(addr + 1u);
            len--;
        }
    }
    vdp->addr = (uint16_t)addr;
    /* A unit-stride fill stores every byte it spans (skipped blocks held
     * the byte already). */
    vdp_stored(vdp, start, total);
}

static void vdp_run_dma_fill(md_vdp_t *vdp, uint16_t val) {
    uint32_t len = ((uint32_t)vdp->reg[20] << 8) | vdp->reg[19];
    uint8_t fill_byte = (uint8_t)(val >> 8);

    if (len == 0u) {
        len = 0x10000u;
    }
    vdp->dma_started = true;
    vdp->dma_started_type = 2u;
    vdp->dma_started_len = len;

    vdp_write_target16(vdp, val);
    if ((vdp->code & 0x0Fu) == 0x01u && vdp->reg[15] == 1u) {
        vdp_fill_tiles(vdp, fill_byte, len);
    } else if ((vdp->code & 0x0Fu) == 0x01u) {
        for (uint32_t i = 0; i < len; i++) {
            uint16_t dst = (uint16_t)(vdp->addr ^ 1u);
            const bool changed = vdp->vram[dst] != fill_byte;
            vdp->vram[dst] = fill_byte;
            vdp_mark_vram_word(vdp, dst & 0xFFFEu, changed);
            vdp_stored(vdp, dst & 0xFFFEu, 2u);
            vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
        }
    }

    vdp->reg[19] = 0u;
    vdp->reg[20] = 0u;
    vdp->dma_bytes_total += len;
    vdp->code &= 0x0Fu;
}

void md_vdp_init(md_vdp_t *vdp, uint8_t vram[static MD_VRAM_SIZE],
                 md_vdp_dma_read16_fn dma_read16, void *dma_ctx) {
    vdp->vram = vram;
    vdp->dma_rom = NULL;
    vdp->dma_rom_size = 0u;
    vdp->dma_wram = NULL;
    vdp->census = NULL;
    vdp->take = NULL;
    vdp->take_lo = 0u;
    vdp->take_hi = 0x10000u;
    vdp->take_ctx = NULL;
    vdp->dma_read16 = dma_read16;
    vdp->dma_ctx = dma_ctx;
    md_vdp_reset(vdp);
}

void md_vdp_reset(md_vdp_t *vdp) {
    md_vdp_dma_read16_fn dma_read16 = vdp->dma_read16;
    void *dma_ctx = vdp->dma_ctx;
    uint8_t *vram = vdp->vram;
    const uint8_t *dma_rom = vdp->dma_rom;
    uint32_t dma_rom_size = vdp->dma_rom_size;
    const uint8_t *dma_wram = vdp->dma_wram;
    /* The hook and census are the runtime's, not VDP state (EXP-0098 review). */
    md_vdp_take_fn take = vdp->take;
    void *take_ctx = vdp->take_ctx;
    md_vdp_census_t *census = vdp->census;

    memset(vdp, 0, sizeof(*vdp));
    memset(vram, 0, MD_VRAM_SIZE);
    vdp->vram = vram;
    vdp->dma_rom = dma_rom;
    vdp->dma_rom_size = dma_rom_size;
    vdp->dma_wram = dma_wram;
    vdp->dma_read16 = dma_read16;
    vdp->dma_ctx = dma_ctx;
    vdp->take = take;
    vdp->take_ctx = take_ctx;
    vdp->take_lo = 0u; /* all of VRAM until the owner narrows it */
    vdp->take_hi = 0x10000u;
    vdp->census = census;
    vdp->status = 0x3600u;
}

uint16_t md_vdp_ctrl_read16(md_vdp_t *vdp) {
    uint16_t st = 0x3600u;

    vdp->pending = false;
    if (vdp->vint_pending) {
        st |= 0x0080u;
    }
    if (vdp->in_vblank) {
        st |= 0x0008u;
    }
    if (vdp->in_hblank) {
        st |= 0x0004u;
    }
    if (vdp->pal_mode) {
        st |= 0x0001u;
    }
    vdp->status = st;
    return st;
}

/*
 * A DMA the second command word starts. Out of line (EXP-0077): inlined, its
 * copy loops gave every control write a large prologue and stack frame,
 * and most control writes are register writes or address commands.
 */
#if defined(__GNUC__) || defined(__clang__)
__attribute__((__noinline__))
#endif
static void vdp_start_dma(md_vdp_t *vdp) {
    uint8_t mode = (uint8_t)((vdp->reg[23] >> 6) & 0x03u);
    if (mode == 0u || mode == 1u) {
        vdp_run_dma_68k(vdp);
    } else if (mode == 2u) {
        vdp->dma_fill_pending = true;
    } else {
        vdp_run_dma_copy(vdp);
    }
}

void md_vdp_ctrl_write16(md_vdp_t *vdp, uint16_t val) {
    if (!vdp->pending && (val & 0xC000u) == 0x8000u) {
        uint8_t r = (uint8_t)((val >> 8) & 0x1Fu);
        uint8_t d = (uint8_t)(val & 0xFFu);
        if (r < 24u) {
            vdp->reg[r] = d;
        }
        if (r == 0u && (d & 0x10u) != 0u && vdp->census != NULL) {
            vdp->census->hint_on++;
        }
        vdp->code &= 0x0Fu;
        return;
    }

    if (!vdp->pending) {
        vdp->cmd_latch = val;
        vdp->pending = true;
        vdp->code = (uint8_t)((vdp->code & 0x3Cu) | ((val >> 14) & 0x03u));
        vdp->addr = (uint16_t)((vdp->addr & 0xC000u) | (val & 0x3FFFu));
        return;
    }

    vdp->pending = false;
    vdp->code = (uint8_t)(((val >> 2) & 0x3Cu) | ((vdp->cmd_latch >> 14) & 0x03u));
    vdp->addr = (uint16_t)(((val & 0x0003u) << 14) | (vdp->cmd_latch & 0x3FFFu));

    if ((vdp->reg[1] & 0x10u) && (vdp->code & 0x20u)) {
        vdp_start_dma(vdp);
    }
}

uint16_t md_vdp_data_read16(md_vdp_t *vdp) {
    uint16_t val = 0u;

    vdp->pending = false;
    if (vdp->census != NULL) {
        switch (vdp->code & 0x0Fu) {
            case 0x00u: vdp->census->vram_reads++; break;
            case 0x04u: vdp->census->vsram_reads++; break;
            case 0x08u: vdp->census->cram_reads++; break;
            default: break;
        }
    }
    switch (vdp->code & 0x0Fu) {
        case 0x00u: {
            uint16_t even = vdp->addr & 0xFFFEu;
            val = (uint16_t)(((uint16_t)vdp->vram[even] << 8) | vdp->vram[even + 1u]);
            break;
        }
        case 0x08u:
            val = vdp->cram[(vdp->addr >> 1) & 0x3Fu];
            break;
        case 0x04u: {
            uint16_t idx = (vdp->addr >> 1) & 0x3Fu;
            if (idx < 40u) {
                val = vdp->vsram[idx];
            }
            break;
        }
        default:
            break;
    }
    vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
    return val;
}

bool md_vdp_data_write_vram(md_vdp_t *vdp, uint16_t val) {
    const uint32_t addr = vdp->addr;
    if (vdp->dma_fill_pending || (vdp->code & 0x0Fu) != 0x01u || (addr & 1u) != 0u) {
        return false;
    }
    vdp->pending = false;
    if (vdp_take_word(vdp, MD_VDP_TAKE_VRAM, (uint16_t)addr, val)) {
        vdp->addr = (uint16_t)(addr + vdp->reg[15]);
        return true;
    }
    uint8_t *p = vdp->vram + addr;
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__) && \
    (defined(__GNUC__) || defined(__clang__))
    if (((uintptr_t)p & 1u) == 0u) {
        vdp_u16_alias_t *const wp = (vdp_u16_alias_t *)(void *)p;
        if (*wp != val) {
            *wp = val;
            vdp_tile_changed(vdp, addr);
        }
    } else
#endif
    {
        const uint8_t hi = (uint8_t)(val >> 8);
        const uint8_t lo = (uint8_t)val;
        if (p[0] != hi || p[1] != lo) {
            p[0] = hi;
            p[1] = lo;
            vdp_tile_changed(vdp, addr);
        }
    }
    const bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    const uint32_t satb = (uint32_t)(vdp->reg[5] & (h40 ? 0x7Eu : 0x7Fu)) << 9;
    if (addr - satb < (h40 ? 0x400u : 0x200u)) {
        if (vdp->sat[(addr - satb) >> 1] != val) {
            vdp->sat[(addr - satb) >> 1] = val;
            vdp->sat_dirty = true;
        }
    }
    vdp->addr = (uint16_t)(addr + vdp->reg[15]);
    return true;
}

void md_vdp_data_write16(md_vdp_t *vdp, uint16_t val) {
    vdp->pending = false;
    if (vdp->dma_fill_pending) {
        vdp->dma_fill_pending = false;
        vdp_run_dma_fill(vdp, val);
        return;
    }

    vdp_write_target16(vdp, val);
    vdp->addr = (uint16_t)(vdp->addr + vdp->reg[15]);
}

uint16_t md_vdp_hv_read16(const md_vdp_t *vdp, uint16_t line_cycle) {
    uint16_t line = vdp->scanline;
    uint8_t vc;
    uint8_t hc;

    if (vdp->pal_mode) {
        vc = (line <= 0x102u) ? (uint8_t)line : (uint8_t)(line - 0x39u);
    } else {
        vc = (line <= 0xEAu) ? (uint8_t)line : (uint8_t)(line - 6u);
    }

    if (line_cycle >= 488u) {
        line_cycle = 487u;
    }
    if (line_cycle < 380u) {
        uint16_t h_max = (vdp->reg[12] & 0x01u) ? 0xB6u : 0x93u;
        hc = (uint8_t)((line_cycle * h_max) / 380u);
    } else {
        uint16_t h_blank = (vdp->reg[12] & 0x01u) ? 0xE4u : 0xE9u;
        uint16_t span = (uint16_t)(0x100u - h_blank);
        hc = (uint8_t)(h_blank + (((line_cycle - 380u) * span) / 108u));
    }

    return (uint16_t)(((uint16_t)vc << 8) | hc);
}

uint16_t md_vdp_width(const md_vdp_t *vdp) {
    return (vdp->reg[12] & 0x01u) ? 320u : 256u;
}

uint16_t md_vdp_height(const md_vdp_t *vdp) {
    return (vdp->reg[1] & 0x08u) ? 240u : 224u;
}

uint16_t md_vdp_ntab(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[2] & 0x38u)) << 10);
}

uint16_t md_vdp_ntwb(const md_vdp_t *vdp) {
    uint16_t mask = (vdp->reg[12] & 0x01u) ? 0x3Cu : 0x3Eu;
    return (uint16_t)(((uint16_t)(vdp->reg[3] & mask)) << 10);
}

uint16_t md_vdp_ntbb(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[4] & 0x07u)) << 13);
}

uint16_t md_vdp_satb(const md_vdp_t *vdp) {
    uint16_t mask = (vdp->reg[12] & 0x01u) ? 0x7Eu : 0x7Fu;
    return (uint16_t)(((uint16_t)(vdp->reg[5] & mask)) << 9);
}

uint16_t md_vdp_hscb(const md_vdp_t *vdp) {
    return (uint16_t)(((uint16_t)(vdp->reg[13] & 0x3Fu)) << 10);
}
