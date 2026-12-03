#include "sor2_render.h"

#include <string.h>

#include "md_vdp.h"

sor2_render_t sor2_render;

/* The registers the claimed window was computed from. */
static uint8_t s_reg5, s_reg12, s_reg13;

void sor2_render_reset(void) {
    memset(&sor2_render, 0, sizeof(sor2_render));
}

/* Keep `bytes` bus-order bytes as words; true when any word changed. */
static bool keep_words(uint16_t *dst, const uint8_t *src, uint32_t bytes) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    if (memcmp(dst, src, bytes) == 0) {
        return false;
    }
    memcpy(dst, src, bytes);
    return true;
#else
    bool changed = false;
    for (uint32_t i = 0; i + 1u < bytes; i += 2u) {
        const uint16_t w = (uint16_t)(((uint16_t)src[i] << 8) | src[i + 1u]);
        if (dst[i >> 1] != w) {
            dst[i >> 1] = w;
            changed = true;
        }
    }
    return changed;
#endif
}

/*
 * Keep the part of [addr, addr + bytes) that falls in [base, base + size)
 * in `copy` (word offset from base); true when the whole run is inside.
 */
static bool keep(uint16_t *copy, uint32_t base, uint32_t size, uint32_t addr, const uint8_t *src,
                 uint32_t bytes, bool *changed) {
    const uint32_t end = addr + bytes;
    const uint32_t lo = addr > base ? addr : base;
    const uint32_t hi = end < base + size ? end : base + size;
    if (lo >= hi) {
        return false;
    }
    if (keep_words(copy + ((lo - base) >> 1), src + (lo - addr), hi - lo)) {
        *changed = true;
    }
    return lo == addr && hi == end;
}

/* The claimed window from the registers, recomputed when they change. */
static void claim_window(const md_vdp_t *vdp) {
    if (sor2_render.sat_bytes != 0u && vdp->reg[5] == s_reg5 && vdp->reg[12] == s_reg12 &&
        vdp->reg[13] == s_reg13) {
        return;
    }
    s_reg5 = vdp->reg[5];
    s_reg12 = vdp->reg[12];
    s_reg13 = vdp->reg[13];
    sor2_render.satb = md_vdp_satb(vdp);
    sor2_render.sat_bytes = (vdp->reg[12] & 0x01u) ? 0x280u : 0x200u;
    sor2_render.hscb = md_vdp_hscb(vdp);
}

bool sor2_render_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes) {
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
            if (sor2_render.vsram[idx] != v) {
                sor2_render.vsram[idx] = v;
                sor2_render.vs_changed = true;
            }
        }
        return whole;
    }
    if (target != MD_VDP_TAKE_VRAM) {
        return false;
    }
    claim_window(vdp);
    const uint32_t end = (uint32_t)addr + bytes;
    const uint32_t satb = sor2_render.satb;
    const uint32_t hscb = sor2_render.hscb;
    const bool near_sat = addr < satb + sor2_render.sat_bytes && end > satb;
    const bool near_hs = addr < hscb + sizeof(sor2_render.hscroll) && end > hscb;
    if (!near_sat && !near_hs) {
        return false;
    }
    const bool in_sat = near_sat && keep(sor2_render.sat, satb, sor2_render.sat_bytes, addr, src,
                                         bytes, &sor2_render.sat_changed);
    const bool in_hs = near_hs && keep(sor2_render.hscroll, hscb, sizeof(sor2_render.hscroll),
                                       addr, src, bytes, &sor2_render.hs_changed);
    return in_sat || in_hs;
}
