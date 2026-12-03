#include "md_render.h"

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

static const uint8_t k_md_color_lut[8] = {
    0u, 36u, 73u, 109u, 146u, 182u, 219u, 255u
};

static uint16_t read_vram_word(const md_vdp_t *vdp, uint16_t addr) {
    uint16_t even = addr & 0xFFFEu;
    return (uint16_t)(((uint16_t)vdp->vram[even] << 8) | vdp->vram[even + 1u]);
}

static uint8_t read_tile_pixel(const md_vdp_t *vdp,
                               uint16_t tile_idx,
                               uint8_t tx,
                               uint8_t ty,
                               bool hflip,
                               bool vflip) {
    uint16_t addr;
    uint8_t b;

    if (hflip) {
        tx = (uint8_t)(7u - tx);
    }
    if (vflip) {
        ty = (uint8_t)(7u - ty);
    }

    addr = (uint16_t)(((tile_idx & 0x07FFu) * 32u + (uint16_t)ty * 4u + (uint16_t)(tx >> 1)) &
                      0xFFFFu);
    b = vdp->vram[addr];
    return (tx & 1u) ? (uint8_t)(b & 0x0Fu) : (uint8_t)((b >> 4) & 0x0Fu);
}

static void sample_plane_cell(const md_vdp_t *vdp,
                              uint16_t table_base,
                              uint16_t plane_w,
                              uint16_t plane_h,
                              uint16_t px,
                              uint16_t py,
                              uint8_t *out_color,
                              uint8_t *out_prio) {
    uint16_t cx = (uint16_t)((px >> 3) & (plane_w - 1u));
    uint16_t cy = (uint16_t)((py >> 3) & (plane_h - 1u));
    uint16_t entry_addr = (uint16_t)(table_base + (cy * plane_w + cx) * 2u);
    uint16_t entry = read_vram_word(vdp, entry_addr);
    uint8_t pal = (uint8_t)((entry >> 13) & 0x03u);
    bool vflip = (entry & 0x1000u) != 0u;
    bool hflip = (entry & 0x0800u) != 0u;
    uint16_t tile = entry & 0x07FFu;
    uint8_t c = read_tile_pixel(vdp, tile, (uint8_t)(px & 7u), (uint8_t)(py & 7u), hflip, vflip);

    if (c == 0u) {
        *out_color = 0u;
        *out_prio = 0u;
    } else {
        *out_color = (uint8_t)((pal << 4) | c);
        *out_prio = (entry & 0x8000u) ? 1u : 0u;
    }
}

static uint16_t plane_dim_cells(uint8_t code) {
    switch (code & 0x03u) {
        case 0x01u:
            return 64u;
        case 0x03u:
            return 128u;
        default:
            return 32u;
    }
}

static void write_rgb_from_cram(uint16_t cram_word, uint8_t *dst) {
    dst[0] = k_md_color_lut[(cram_word >> 1) & 0x07u];
    dst[1] = k_md_color_lut[(cram_word >> 5) & 0x07u];
    dst[2] = k_md_color_lut[(cram_word >> 9) & 0x07u];
}

void md_render_frame(const md_vdp_t *vdp, uint8_t *rgb) {
    md_render_frame_opts(vdp, rgb, true);
}

void md_render_frame_opts(const md_vdp_t *vdp, uint8_t *rgb, bool line_limit) {
    bool h40 = (vdp->reg[12] & 0x01u) != 0u;
    uint16_t width = md_vdp_width(vdp);
    uint16_t height = md_vdp_height(vdp);
    uint8_t bg_idx = vdp->reg[7] & 0x3Fu;
    uint16_t ntab = md_vdp_ntab(vdp);
    uint16_t ntbb = md_vdp_ntbb(vdp);
    uint16_t ntwb = md_vdp_ntwb(vdp);
    uint16_t satb = md_vdp_satb(vdp);
    uint16_t hscb = md_vdp_hscb(vdp);
    uint16_t plane_w = plane_dim_cells(vdp->reg[16]);
    uint16_t plane_h = plane_dim_cells((uint8_t)(vdp->reg[16] >> 4));
    uint16_t win_w = h40 ? 64u : 32u;
    bool win_rigt = (vdp->reg[17] & 0x80u) != 0u;
    uint16_t win_hp = (uint16_t)(vdp->reg[17] & 0x1Fu) * 2u;
    bool win_down = (vdp->reg[18] & 0x80u) != 0u;
    uint16_t win_vp = (uint16_t)(vdp->reg[18] & 0x1Fu);
    uint8_t hscroll_mode = vdp->reg[11] & 0x03u;
    bool vscroll_2cell = (vdp->reg[11] & 0x04u) != 0u;
    uint16_t max_sat = h40 ? 80u : 64u;
    uint16_t max_line_sprites = h40 ? 20u : 16u;
    uint16_t max_line_pixels = h40 ? 320u : 256u;
    uint16_t mask_x;
    uint16_t mask_y;

    if (plane_w == 128u && plane_h > 32u) {
        plane_h = 32u;
    } else if (plane_w == 64u && plane_h == 128u) {
        plane_h = 64u;
    }
    mask_x = (uint16_t)(plane_w * 8u - 1u);
    mask_y = (uint16_t)(plane_h * 8u - 1u);

    if (!(vdp->reg[1] & 0x40u)) {
        uint16_t bg_cram = vdp->cram[bg_idx];
        uint32_t total = (uint32_t)width * height;
        for (uint32_t i = 0; i < total; i++) {
            write_rgb_from_cram(bg_cram, &rgb[i * 3u]);
        }
        return;
    }

    for (uint16_t y = 0; y < height; y++) {
        uint8_t spr_color[320];
        uint8_t spr_prio[320];
        uint16_t line_sprites = 0u;
        uint16_t line_pixels = 0u;
        uint16_t sat_idx = 0u;
        uint16_t h_row;
        uint16_t hscroll_a;
        uint16_t hscroll_b;
        uint16_t cy = y >> 3;
        bool in_win_v = win_down ? (cy >= win_vp) : (cy < win_vp);

        memset(spr_color, 0, width);
        memset(spr_prio, 0, width);

        for (uint16_t step = 0; step < max_sat; step++) {
            uint16_t entry_addr = (uint16_t)(satb + sat_idx * 8u);
            uint16_t w0 = read_vram_word(vdp, entry_addr);
            uint16_t w1 = read_vram_word(vdp, (uint16_t)(entry_addr + 2u));
            uint16_t w2 = read_vram_word(vdp, (uint16_t)(entry_addr + 4u));
            uint16_t w3 = read_vram_word(vdp, (uint16_t)(entry_addr + 6u));
            uint16_t ypos = w0 & 0x03FFu;
            uint16_t h_cells = (uint16_t)(((w1 >> 10) & 0x03u) + 1u);
            uint16_t v_cells = (uint16_t)(((w1 >> 8) & 0x03u) + 1u);
            uint16_t next_link = w1 & 0x007Fu;
            uint16_t xpos = w3 & 0x01FFu;
            int sy = (int)y - ((int)ypos - 128);
            int spr_h = (int)(v_cells * 8u);

            if (sy >= 0 && sy < spr_h) {
                if ((line_limit && line_sprites >= max_line_sprites) || xpos == 0u) {
                    break;
                }
                line_sprites++;

                {
                    int spr_w = (int)(h_cells * 8u);
                    int sx0 = (int)xpos - 128;
                    uint8_t s_prio = (w2 & 0x8000u) ? 1u : 0u;
                    uint8_t s_pal = (uint8_t)((w2 >> 13) & 0x03u);
                    bool s_vflip = (w2 & 0x1000u) != 0u;
                    bool s_hflip = (w2 & 0x0800u) != 0u;
                    uint16_t base_tile = w2 & 0x07FFu;
                    int sample_y = s_vflip ? (spr_h - 1 - sy) : sy;
                    uint16_t tile_row = (uint16_t)(sample_y >> 3);
                    uint8_t ty = (uint8_t)(sample_y & 7);

                    for (int dx = 0; dx < spr_w; dx++) {
                        int screen_x;
                        int sample_x;
                        uint16_t tile_col;
                        uint16_t tile_idx;
                        uint8_t c;

                        if (line_limit && line_pixels >= max_line_pixels) {
                            break;
                        }
                        line_pixels++;

                        screen_x = sx0 + dx;
                        if (screen_x < 0 || screen_x >= (int)width || spr_color[screen_x] != 0u) {
                            continue;
                        }

                        sample_x = s_hflip ? (spr_w - 1 - dx) : dx;
                        tile_col = (uint16_t)(sample_x >> 3);
                        tile_idx = (uint16_t)(base_tile + tile_col * v_cells + tile_row);
                        c = read_tile_pixel(vdp,
                                            tile_idx,
                                            (uint8_t)(sample_x & 7),
                                            ty,
                                            false,
                                            false);
                        if (c != 0u) {
                            spr_color[screen_x] = (uint8_t)((s_pal << 4) | c);
                            spr_prio[screen_x] = s_prio;
                        }
                    }
                }
            }

            if (next_link == 0u || next_link >= max_sat) {
                break;
            }
            sat_idx = next_link;
        }

        switch (hscroll_mode) {
            case 0u:
                h_row = 0u;
                break;
            case 1u:
                h_row = y & 7u;
                break;
            case 2u:
                h_row = y & (uint16_t)~7u;
                break;
            default:
                h_row = y;
                break;
        }

        hscroll_a = read_vram_word(vdp, (uint16_t)(hscb + h_row * 4u)) & 0x03FFu;
        hscroll_b = read_vram_word(vdp, (uint16_t)(hscb + h_row * 4u + 2u)) & 0x03FFu;

        for (uint16_t x = 0; x < width; x++) {
            uint16_t vscroll_idx_a = vscroll_2cell ? (uint16_t)((x >> 4) * 2u) : 0u;
            uint16_t vscroll_idx_b = (uint16_t)(vscroll_idx_a + 1u);
            uint16_t vscroll_a = (vscroll_idx_a < 40u) ? (vdp->vsram[vscroll_idx_a] & 0x07FFu) : 0u;
            uint16_t vscroll_b = (vscroll_idx_b < 40u) ? (vdp->vsram[vscroll_idx_b] & 0x07FFu) : 0u;
            uint16_t bx = (uint16_t)((x - hscroll_b) & mask_x);
            uint16_t by = (uint16_t)((y + vscroll_b) & mask_y);
            uint8_t b_col = 0u;
            uint8_t b_prio = 0u;
            uint8_t a_col = 0u;
            uint8_t a_prio = 0u;
            uint8_t s_col = spr_color[x];
            uint8_t s_prio = spr_prio[x];
            uint16_t cx = x >> 3;
            bool in_win_h = win_rigt ? (cx >= win_hp) : (cx < win_hp);
            uint8_t final_idx;

            sample_plane_cell(vdp, ntbb, plane_w, plane_h, bx, by, &b_col, &b_prio);

            if (in_win_h || in_win_v) {
                sample_plane_cell(vdp, ntwb, win_w, 32u, x, y, &a_col, &a_prio);
            } else {
                uint16_t ax = (uint16_t)((x - hscroll_a) & mask_x);
                uint16_t ay = (uint16_t)((y + vscroll_a) & mask_y);
                sample_plane_cell(vdp, ntab, plane_w, plane_h, ax, ay, &a_col, &a_prio);
            }

            if (s_col != 0u && s_prio != 0u) {
                final_idx = s_col;
            } else if (a_col != 0u && a_prio != 0u) {
                final_idx = a_col;
            } else if (b_col != 0u && b_prio != 0u) {
                final_idx = b_col;
            } else if (s_col != 0u) {
                final_idx = s_col;
            } else if (a_col != 0u) {
                final_idx = a_col;
            } else if (b_col != 0u) {
                final_idx = b_col;
            } else {
                final_idx = bg_idx;
            }

            write_rgb_from_cram(vdp->cram[final_idx], &rgb[((uint32_t)y * width + x) * 3u]);
        }
    }
}
