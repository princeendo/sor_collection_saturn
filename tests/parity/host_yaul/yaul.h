#ifndef HOST_YAUL_H
#define HOST_YAUL_H

/*
 * As much of libyaul as src/sor2/render/sor2_rnd.c names, for the host's picture check
 * (sor1_pictures.h): VDP memory is arrays, and what the renderer sets is kept in g_sat.
 * VRAM and CRAM words are in the host's own order, except cells, which are bytes.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef int32_t fix16_t;
typedef struct { int16_t x, y; } int16_vec2_t;
#define INT16_VEC2_INITIALIZER(x_, y_) { (int16_t)(x_), (int16_t)(y_) }

typedef uintptr_t vdp2_vram_t;
typedef enum { VDP2_SCRN_NBG0, VDP2_SCRN_NBG1, VDP2_SCRN_NBG2, VDP2_SCRN_NBG3 } vdp2_scrn_t;
typedef enum {
    VDP2_SCRN_NBG0_DISP = 1, VDP2_SCRN_NBG1_DISP = 2, VDP2_SCRN_NBG2_DISP = 4, VDP2_SCRN_NBG3_DISP = 8
} vdp2_scrn_disp_t;

typedef struct {
    uint16_t mpofn, mpabn0, mpcdn0, mpabn1, mpcdn1, mpabn2, mpcdn2, mpabn3, mpcdn3;
    uint16_t scrctl, lsta0u, lsta0l, lsta1u, lsta1l;
    uint16_t sfprmd, wctla, wctlb, wpsx0, wpex0, wpsy0, wpey0, wpsx1, wpex1, wpsy1, wpey1;
} vdp2_registers_t;

/* mp* and lsta* hold the bank's address in units of $400: enough to find a map or table again. */
extern struct host_sat {
    uint8_t vdp2[0x80000] __attribute__((aligned(0x4000)));
    uint8_t vdp1[0x80000];
    uint16_t cram[2048];
    vdp2_registers_t regs;
    fix16_t x[4], y[4];
    uintptr_t vcs;
    unsigned disp;
} g_sat;

#define VDP2_VRAM_ADDR(bank, off) ((uintptr_t)g_sat.vdp2 + ((uintptr_t)(bank) << 17) + (off))
#define VDP2_CRAM_ADDR(i)         ((uintptr_t)&g_sat.cram[i])
#define VDP1_VRAM(off)            ((uintptr_t)g_sat.vdp1 + (off))
#define VDP1(reg)                 0
#define MEMORY_READ(size, at)     0x0002u /* EDSR: the plot has ended */
static inline uint16_t cpu_frt_count_get(void) { return 0u; }
static inline vdp2_registers_t *vdp2_regs_get(void) { return &g_sat.regs; }

enum { VDP2_SCRN_CCC_PALETTE_16, VDP2_VRAM_CTL_COEFFICIENT_TABLE_VRAM, VDP2_VRAM_CTL_MODE_PART_BANK_BOTH,
       VDP2_SCRN_LS_HORZ = 1, VDP2_VRAM_CYCP_VCSTDR_NBG0, VDP2_VRAM_CYCP_PNDR_NBG0, VDP2_VRAM_CYCP_PNDR_NBG1,
       VDP2_VRAM_CYCP_PNDR_NBG2, VDP2_VRAM_CYCP_PNDR_NBG3, VDP2_VRAM_CYCP_CHPNDR_NBG0, VDP2_VRAM_CYCP_CHPNDR_NBG1,
       VDP2_VRAM_CYCP_CHPNDR_NBG2, VDP2_VRAM_CYCP_CHPNDR_NBG3, VDP2_VRAM_CYCP_CPU_RW,
       VDP2_VRAM_CYCP_NO_ACCESS };
#define VDP2_CRAM_MODE_0_OFFSET(a, b, c) 0

typedef struct {
    vdp2_scrn_t scroll_screen;
    int cc_count, character_size, pnd_size, auxiliary_mode, plane_size, color_palette;
    vdp2_vram_t cp_table;
    struct { vdp2_vram_t plane_a, plane_b, plane_c, plane_d; } map_bases;
} vdp2_scrn_cell_format_t;
typedef struct { vdp2_scrn_t scroll_screen; vdp2_vram_t table; int interval, enable; } vdp2_scrn_ls_format_t;
typedef struct { vdp2_scrn_t scroll_screen; vdp2_vram_t table; } vdp2_scrn_vcs_format_t;
typedef struct { int coefficient_table, vram_mode; } vdp2_vram_ctl_t;
typedef struct { struct { int t0, t1, t2, t3, t4, t5, t6, t7; } pt[4]; } vdp2_vram_cycp_t;

/* A 64 x 64 page of 2-word names is $4000 bytes; four planes, two to a register. */
static inline void vdp2_scrn_cell_format_set(const vdp2_scrn_cell_format_t *f) {
    uint16_t *const mp = &g_sat.regs.mpabn0 + 2 * (int)f->scroll_screen;
#define HOST_PAGE(p) (uint16_t)(((p) - (uintptr_t)g_sat.vdp2) >> 14)
    mp[0] = (uint16_t)(HOST_PAGE(f->map_bases.plane_b) << 8 | HOST_PAGE(f->map_bases.plane_a));
    mp[1] = (uint16_t)(HOST_PAGE(f->map_bases.plane_d) << 8 | HOST_PAGE(f->map_bases.plane_c));
#undef HOST_PAGE
}
static inline void vdp2_scrn_ls_set(const vdp2_scrn_ls_format_t *f) {
    uint16_t *const at = f->scroll_screen == VDP2_SCRN_NBG0 ? &g_sat.regs.lsta0u : &g_sat.regs.lsta1u;
    const uint32_t off = (uint32_t)(f->table - (uintptr_t)g_sat.vdp2);
    const uint16_t bit = f->scroll_screen == VDP2_SCRN_NBG0 ? 0x0002u : 0x0200u;
    at[0] = (uint16_t)(off >> 16);
    at[1] = (uint16_t)off;
    g_sat.regs.scrctl = (uint16_t)((g_sat.regs.scrctl & ~bit) | (f->enable != 0 ? bit : 0u));
}
static inline void vdp2_scrn_vcs_set(const vdp2_scrn_vcs_format_t *f) { g_sat.vcs = f->table; }
static inline void vdp2_vram_control_set(const vdp2_vram_ctl_t *c) { (void)c; }
static inline void vdp2_vram_cycp_set(const vdp2_vram_cycp_t *c) { (void)c; }
static inline void vdp2_cram_mode_set(int m) { (void)m; }
static inline void vdp2_scrn_priority_set(vdp2_scrn_t s, int p) { (void)s; (void)p; }
static inline void vdp2_sprite_priority_set(int s, int p) { (void)s; (void)p; }
static inline void vdp2_scrn_scroll_x_set(vdp2_scrn_t s, fix16_t v) { g_sat.x[s] = v; }
static inline void vdp2_scrn_scroll_y_set(vdp2_scrn_t s, fix16_t v) { g_sat.y[s] = v; }
static inline void vdp2_scrn_display_clear(void) { g_sat.disp = 0u; }
static inline void vdp2_scrn_display_set(vdp2_scrn_disp_t d) { g_sat.disp |= (unsigned)d; }

/* VDP1 commands: the hardware's 16 words, in pairs as sor2_draw.c stores them (big end first). */
typedef union {
    uint32_t pair[8];
} vdp1_cmdt_t;
typedef union { uint16_t raw; struct { uint16_t color_mode : 3, pad : 3, trans_pixel_disable : 1, end_code_disable : 1,
                                       pad2 : 3, pre_clipping_disable : 1, pad3 : 4; } bits; } vdp1_cmdt_draw_mode_t;
typedef struct { uint16_t raw; struct { struct { uint16_t pr, cc, dc; } data; } type_0; } vdp1_cmdt_color_bank_t;
enum { CMDT_PMOD_CM_COLOR_BANK_16_COLORS = 0, CMDT_VTX_NORMAL_SPRITE = 0, CMDT_VTX_SYSTEM_CLIP = 2 };
#define HOST_CTRL(c, v) ((c)->pair[0] = ((c)->pair[0] & 0x0030FFFFu) | (uint32_t)(v) << 16)
static inline void vdp1_cmdt_end_set(vdp1_cmdt_t *c) { c->pair[0] |= 0x80000000u; }
static inline void vdp1_cmdt_system_clip_coord_set(vdp1_cmdt_t *c) { HOST_CTRL(c, 9u); }
static inline void vdp1_cmdt_local_coord_set(vdp1_cmdt_t *c) { HOST_CTRL(c, 10u); }
static inline void vdp1_cmdt_normal_sprite_set(vdp1_cmdt_t *c) { HOST_CTRL(c, 0u); }
static inline void vdp1_cmdt_polygon_set(vdp1_cmdt_t *c) { HOST_CTRL(c, 4u); }
static inline void vdp1_cmdt_param_draw_mode_set(vdp1_cmdt_t *c, vdp1_cmdt_draw_mode_t m) {
    c->pair[1] = (c->pair[1] & 0xFFFFu) | (uint32_t)m.raw << 16;
}
static inline void vdp1_cmdt_param_color_mode0_set(vdp1_cmdt_t *c, vdp1_cmdt_color_bank_t b) { /* sprite type 0 */
    c->pair[1] = (c->pair[1] & 0xFFFF0000u) | (uint32_t)b.type_0.data.pr << 14 | b.type_0.data.dc;
}
#define vdp1_cmdt_param_color_bank_set vdp1_cmdt_param_color_mode0_set
static inline void vdp1_cmdt_param_horizontal_flip_set(vdp1_cmdt_t *c, bool on) { if (on) c->pair[0] |= 0x00100000u; }
static inline void vdp1_cmdt_param_vertical_flip_set(vdp1_cmdt_t *c, bool on) { if (on) c->pair[0] |= 0x00200000u; }
static inline void vdp1_cmdt_param_char_base_set(vdp1_cmdt_t *c, uint32_t at) { c->pair[2] = at << 13 | (c->pair[2] & 0xFFFFu); }
static inline void vdp1_cmdt_param_size_set(vdp1_cmdt_t *c, unsigned w, unsigned h) {
    c->pair[2] = (c->pair[2] & 0xFFFF0000u) | w / 8u << 8 | h;
}
static inline void vdp1_cmdt_param_vertex_set(vdp1_cmdt_t *c, int k, const int16_vec2_t *v) {
    c->pair[3 + k] = (uint32_t)(uint16_t)v->x << 16 | (uint16_t)v->y;
}
static inline void vdp1_cmdt_param_vertices_set(vdp1_cmdt_t *c, const int16_vec2_t *v) {
    for (int k = 0; k < 4; k++) vdp1_cmdt_param_vertex_set(c, k, &v[k]);
}

#endif
