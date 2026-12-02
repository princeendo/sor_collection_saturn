#include "sor2_tables.h"

#include <string.h>

#include "md_vdp.h"

sor2_tables_t sor2_tables;

void sor2_tables_reset(void) {
    memset(&sor2_tables, 0, sizeof(sor2_tables));
}

/*
 * Keep the part of [addr, addr + bytes) that falls in [base, base + size)
 * in `copy` (offset from base); true when the whole run is inside.
 */
static bool keep(uint8_t *copy, uint32_t base, uint32_t size, uint32_t addr, const uint8_t *src,
                 uint32_t bytes, bool *changed) {
    const uint32_t end = addr + bytes;
    const uint32_t lo = addr > base ? addr : base;
    const uint32_t hi = end < base + size ? end : base + size;
    if (lo >= hi) {
        return false;
    }
    uint8_t *dst = copy + (lo - base);
    const uint8_t *from = src + (lo - addr);
    if (memcmp(dst, from, hi - lo) != 0) {
        memcpy(dst, from, hi - lo);
        *changed = true;
    }
    return lo == addr && hi == end;
}

bool sor2_tables_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes) {
    const md_vdp_t *vdp = (const md_vdp_t *)ctx;
    if (target == MD_VDP_TAKE_VSRAM) {
        bool whole = true;
        for (uint32_t i = 0; i + 1u < bytes; i += 2u) {
            const uint32_t idx = ((uint32_t)addr + i) >> 1;
            if (idx >= 40u) {
                whole = false;
                continue;
            }
            const uint16_t v = (uint16_t)((((uint16_t)src[i] << 8) | src[i + 1u]) & 0x07FFu);
            if (sor2_tables.vsram[idx] != v) {
                sor2_tables.vsram[idx] = v;
                sor2_tables.vs_changed = true;
            }
        }
        return whole;
    }
    if (target != MD_VDP_TAKE_VRAM) {
        return false;
    }
    const uint32_t sat_size = (vdp->reg[12] & 0x01u) ? 0x280u : 0x200u;
    const bool in_sat = keep(sor2_tables.sat, md_vdp_satb(vdp), sat_size, addr, src, bytes,
                             &sor2_tables.sat_changed);
    const bool in_hs = keep(sor2_tables.hscroll, md_vdp_hscb(vdp), sizeof(sor2_tables.hscroll),
                            addr, src, bytes, &sor2_tables.hs_changed);
    return in_sat || in_hs;
}
