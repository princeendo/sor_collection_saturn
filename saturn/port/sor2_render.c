#include "sor2_render.h"

#include <stddef.h>
#include <string.h>

#include "md_vdp.h"

sor2_render_t sor2_render;
_Static_assert(offsetof(sor2_render_t, hscroll) % 4u == 0u, "hs_pair loads line pairs as 32-bit words");

/* The registers the claimed window was computed from. */
static uint8_t s_reg5, s_reg12, s_reg13;

void sor2_render_reset(void) {
    memset(&sor2_render, 0, sizeof(sor2_render));
}

/* Keep `bytes` bus-order bytes as words; true when any word changed. */
static bool keep_words(uint16_t *dst, const uint8_t *src, uint32_t bytes) {
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    if ((((uintptr_t)dst | (uintptr_t)src | bytes) & 3u) == 0u) {
        /* 32 bits at a time: newlib's memcmp compares byte by byte (EXP-0100). */
        rnd_word_t *const d = (rnd_word_t *)(void *)dst;
        const rnd_word_t *const s = (const rnd_word_t *)(const void *)src;
        uint32_t diff = 0u;
        for (uint32_t i = 0; i < bytes / 4u; i++) {
            const uint32_t v = s[i];
            diff |= d[i] ^ v;
            d[i] = v;
        }
        return diff != 0u;
    }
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

/*
 * The claimed window follows registers 5, 12 and 13 (EXP-0099). When it
 * moves, the old table goes back to the guest VRAM (where the Genesis
 * would still have it) and the new one is loaded from there; changed is
 * set. The first window after a reset is loaded with no flag (phase 1's
 * reset ruling: the conversion converts everything on its first frame).
 */
static void reload(uint16_t *copy, const md_vdp_t *vdp, uint32_t base, uint32_t bytes) {
    for (uint32_t i = 0; i < bytes; i += 2u) {
        const uint32_t a = (base + i) & 0xFFFFu;
        copy[i >> 1] = (uint16_t)(((uint16_t)vdp->vram[a] << 8) | vdp->vram[(a + 1u) & 0xFFFFu]);
    }
}

static void write_back(md_vdp_t *vdp, uint32_t base, const uint16_t *copy, uint32_t bytes) {
    uint8_t buf[sizeof(sor2_render.hscroll)];
    for (uint32_t i = 0; i < bytes; i += 2u) {
        buf[i] = (uint8_t)(copy[i >> 1] >> 8);
        buf[i + 1u] = (uint8_t)copy[i >> 1];
    }
    md_vdp_store_vram(vdp, (uint16_t)base, buf, bytes);
}

void sor2_render_sync_bases(md_vdp_t *vdp) {
    const bool first = sor2_render.sat_bytes == 0u;
    if (!first && vdp->reg[5] == s_reg5 && vdp->reg[12] == s_reg12 && vdp->reg[13] == s_reg13) {
        return;
    }
    s_reg5 = vdp->reg[5];
    s_reg12 = vdp->reg[12];
    s_reg13 = vdp->reg[13];
    const uint16_t satb = md_vdp_satb(vdp);
    const uint16_t sat_bytes = (vdp->reg[12] & 0x01u) ? 0x280u : 0x200u;
    const uint16_t hscb = md_vdp_hscb(vdp);
    if (first || satb != sor2_render.satb || sat_bytes != sor2_render.sat_bytes) {
        if (!first) {
            write_back(vdp, sor2_render.satb, sor2_render.sat, sor2_render.sat_bytes);
        }
        reload(sor2_render.sat, vdp, satb, sat_bytes);
        sor2_render.sat_changed = sor2_render.sat_changed || !first;
    }
    if (first || hscb != sor2_render.hscb) {
        if (!first) {
            write_back(vdp, sor2_render.hscb, sor2_render.hscroll, sizeof(sor2_render.hscroll));
        }
        reload(sor2_render.hscroll, vdp, hscb, sizeof(sor2_render.hscroll));
        sor2_render.hs_changed = sor2_render.hs_changed || !first;
    }
    sor2_render.satb = satb;
    sor2_render.sat_bytes = sat_bytes;
    sor2_render.hscb = hscb;
    /* Only words and stores that can touch a claim reach the hook (EXP-0100). */
    const uint32_t hs_end = (uint32_t)hscb + sizeof(sor2_render.hscroll);
    const uint32_t sat_end = (uint32_t)satb + sat_bytes;
    vdp->take_lo = satb < hscb ? satb : hscb;
    vdp->take_hi = sat_end > hs_end ? sat_end : hs_end;
}

bool sor2_render_take(void *ctx, unsigned target, uint16_t addr, const uint8_t *src, uint32_t bytes) {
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
    if (target == MD_VDP_TAKE_CRAM) {
        /* All of CRAM (EXP-0099): 64 colors, each kept as the VDP masks it. */
        bool whole = true;
        for (uint32_t i = 0; i + 1u < bytes; i += 2u) {
            const uint32_t idx = ((uint32_t)addr + i) >> 1;
            if (idx >= 64u) {
                whole = false;
                continue;
            }
            const uint16_t v = (uint16_t)((((uint16_t)src[i] << 8) | src[i + 1u]) & 0x0EEEu);
            if (sor2_render.cram[idx] != v) {
                sor2_render.cram[idx] = v;
                sor2_render.cram_changed[idx >> 5] |= 1u << (idx & 31u);
            }
        }
        return whole;
    }
    if (target != MD_VDP_TAKE_VRAM && target != MD_VDP_TAKE_STORED) {
        return false;
    }
    const md_vdp_t *const vdp = (const md_vdp_t *)ctx;
    if (sor2_render.sat_bytes == 0u || vdp->reg[5] != s_reg5 || vdp->reg[12] != s_reg12 ||
        vdp->reg[13] != s_reg13) {
        sor2_render_sync_bases((md_vdp_t *)ctx);
    }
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
    /* A store the VDP made itself (EXP-0099 review): the copy follows it,
     * and nothing is taken. */
    return target == MD_VDP_TAKE_VRAM && (in_sat || in_hs);
}

/*
 * The VDP1 sprite commands (EXP-0099), as saturn_video.c's
 * build_vdp1_sprites made them from the guest VRAM: the link order walked
 * from entry 0 (a link of 0, out of range or already seen ends it), then
 * emitted back to front so entry 0 draws last; one command per 8-pixel
 * column (Mega Drive sprites are column-major, so a column's cells are
 * contiguous), or per cell where the column wraps the 2048 tiles.
 */
uint16_t sor2_render_build_sprites(const rnd_sprite_words_t *w, bool h40, uint16_t srca_base,
                                   rnd_word_t (*cmds)[8], uint16_t first, uint16_t limit) {
    enum { WIDTH = 320, HEIGHT = 224 };
    const uint32_t max_sat = h40 ? 80u : 64u;
    const uint16_t *const sat = sor2_render.sat;
    uint8_t order[80];
    bool visited[80];
    memset(visited, 0, sizeof(visited));

    uint32_t count = 0u;
    uint32_t idx = 0u;
    while (count < max_sat && !visited[idx]) {
        visited[idx] = true;
        order[count++] = (uint8_t)idx;
        const uint32_t next = sat[idx * 4u + 1u] & 0x007Fu;
        if (next == 0u || next >= max_sat) {
            break;
        }
        idx = next;
    }

    const uint32_t t4 = w->tail[0];
    const uint32_t t5 = w->tail[1];
    const uint32_t t6 = w->tail[2];
    const uint32_t t7 = w->tail[3];
    uint32_t n = first;
    for (int32_t s = (int32_t)count - 1; s >= 0 && n < limit; s--) {
        const uint16_t *const e = &sat[(uint32_t)order[s] * 4u];
        const uint16_t w0 = e[0];
        const uint16_t w1 = e[1];
        const uint16_t w2 = e[2];
        const uint16_t w3 = e[3];
        const int32_t sy0 = (int32_t)(w0 & 0x03FFu) - 128;
        const uint32_t v_cells = ((w1 >> 8) & 0x03u) + 1u;
        if (sy0 >= HEIGHT || sy0 + (int32_t)(v_cells * 8u) <= 0) {
            continue;
        }
        const int32_t sx0 = (int32_t)(w3 & 0x01FFu) - 128;
        const uint32_t h_cells = ((w1 >> 10) & 0x03u) + 1u;
        if (sx0 >= WIDTH || sx0 + (int32_t)(h_cells * 8u) <= 0) {
            continue;
        }
        const bool vflip = (w2 & 0x1000u) != 0u;
        const bool hflip = (w2 & 0x0800u) != 0u;
        const uint32_t base_tile = w2 & 0x07FFu;
        /* Priority (bit 15), palette (14-13), V and H flip (12, 11). */
        const uint32_t *const head = w->head[((w2 >> 11) & 0x1Fu)];
        const uint32_t c0 = head[0];
        const uint32_t c1 = head[1];

        for (uint32_t col = 0u; col < h_cells; col++) {
            const uint32_t src_col = hflip ? h_cells - 1u - col : col;
            const int32_t cx = sx0 + (int32_t)(col * 8u);
            if (cx <= -8 || cx >= WIDTH) {
                continue;
            }
            const uint32_t col_tile = (base_tile + src_col * v_cells) & 0x07FFu;
            const uint32_t xa = (uint32_t)(uint16_t)cx << 16;
            if (col_tile + v_cells <= 2048u) {
                if (n >= limit) {
                    break;
                }
                rnd_word_t *const c = cmds[n++];
                c[0] = c0;
                c[1] = c1;
                c[2] = (((srca_base + col_tile * 4u) & 0xFFFFu) << 16) | 0x100u | (v_cells * 8u);
                c[3] = xa | (uint16_t)sy0;
                c[4] = t4;
                c[5] = t5;
                c[6] = t6;
                c[7] = t7;
                continue;
            }
            for (uint32_t row = 0u; row < v_cells; row++) {
                if (n >= limit) {
                    break;
                }
                const int32_t cy = sy0 + (int32_t)(row * 8u);
                if (cy <= -8 || cy >= HEIGHT) {
                    continue;
                }
                const uint32_t src_row = vflip ? v_cells - 1u - row : row;
                const uint32_t tile = (col_tile + src_row) & 0x07FFu;
                rnd_word_t *const c = cmds[n++];
                c[0] = c0;
                c[1] = c1;
                c[2] = (((srca_base + tile * 4u) & 0xFFFFu) << 16) | 0x108u;
                c[3] = xa | (uint16_t)cy;
                c[4] = t4;
                c[5] = t5;
                c[6] = t6;
                c[7] = t7;
            }
        }
    }
    return (uint16_t)n;
}

/* Line scroll words 2n (plane A) and 2n + 1 (plane B), one 32-bit load on
 * the SH-2 (the table is word-aligned at a multiple of 4 in sor2_render). */
static inline void hs_pair(uint32_t n, uint32_t *a, uint32_t *b) {
    const uint16_t *const p = &sor2_render.hscroll[(2u * n) & 511u];
#if defined(__BYTE_ORDER__) && defined(__ORDER_BIG_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_BIG_ENDIAN__)
    /* A may_alias load: a 4-byte memcpy here became a libc call copying
     * byte by byte, 224 a frame (EXP-0099 profile). */
    const uint32_t v = *(const rnd_word_t *)(const void *)p;
    *a = v >> 16;
    *b = v & 0xFFFFu;
#else
    *a = p[0];
    *b = p[1];
#endif
}

static inline int32_t ls_fix(uint32_t w, uint32_t mask_x) {
    return (int32_t)(((0u - (w & 0x03FFu)) & mask_x) << 16);
}

/*
 * NBG0/NBG1 line scroll from the line scroll snapshot (EXP-0099): 224
 * fix16 values a plane, as saturn_video.c's loops made them. Mode 2: one
 * pair per 8-line cell; mode 1: the first 8 lines' pairs repeat; mode 3:
 * one pair per line. Mode 0 (uniform) is not converted here.
 */
void sor2_render_line_scroll(uint8_t mode, uint16_t mask_x, volatile int32_t *ls_a,
                             volatile int32_t *ls_b) {
    enum { HEIGHT = 224 };
    uint32_t a;
    uint32_t b;
    if (mode == 2u) {
        for (uint32_t cell = 0u; cell < HEIGHT; cell += 8u) {
            hs_pair(cell, &a, &b);
            const int32_t va = ls_fix(a, mask_x);
            const int32_t vb = ls_fix(b, mask_x);
            for (uint32_t dy = 0u; dy < 8u; dy++) {
                ls_a[cell + dy] = va;
                ls_b[cell + dy] = vb;
            }
        }
        return;
    }
    for (uint32_t y = 0u; y < HEIGHT; y++) {
        hs_pair(mode == 1u ? (y & 7u) : y, &a, &b);
        ls_a[y] = ls_fix(a, mask_x);
        ls_b[y] = ls_fix(b, mask_x);
    }
}
