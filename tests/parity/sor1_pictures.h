/*
 * The Saturn's picture on the host (sor1_native_run.c --pictures N): SoR1's build of the
 * renderer (src/sor2/render/sor2_rnd.c on host_yaul/yaul.h) takes the native game's VDP
 * events, builds after every VBlank handler as sor1_sat_main.c does, and what it left in
 * VDP1 and VDP2 memory is drawn here, pixel by pixel. On every Nth tick that picture, in
 * Smooth and in Original, must be md_render's of the same VDP state, as 5-bit levels.
 * This program's own reading of the VDP1 and VDP2 is checked by the emulator's pictures
 * (tools/saturn/sor1_picture_check.sh), not here.
 */
#include <yaul.h>

struct host_sat g_sat;
static uint16_t s_back;

#include "md_render.h"
#include "sat_video.h"

static sat_video_stats_t s_video;
const sat_video_stats_t *sat_video_stats(void) { return &s_video; }
bool sat_video_queue(volatile void *dst, const void *src, size_t size) {
    memcpy((void *)(uintptr_t)dst, src, size);
    return true;
}
void sat_video_backdrop(uint16_t rgb) { s_back = rgb; }
void sat_video_commit(const vdp1_cmdt_t *cmdts, uint16_t count) { (void)cmdts; (void)count; }
bool sat_video_vdp1_plotting(void) { return false; }

/* The two files' names for their own statics. */
#define set_layout rnd_set_layout
#define s_sink     rnd_sink
#include "sor2_draw.c"
#include "sor2_rnd.c"

enum { PIC_W = 320, PIC_H = 224 };
static unsigned long s_every, s_pictures, s_wrong, s_shown;
static const char *s_files; /* --picture-files */
static uint16_t s_frame[PIC_H][PIC_W]; /* the VDP1's: 0, or priority bit 14 and a colour */

static uint8_t cell_dot(const uint8_t *cell, unsigned x, unsigned y) {
    const uint8_t two = cell[y * 4u + x / 2u];
    return (x & 1u) != 0u ? two & 15u : two >> 4;
}

/* The command list, as far as the renderer uses it: normal sprites and user clipping. */
static void draw_vdp1(void) {
    int cx0 = 0, cy0 = 0, cx1 = PIC_W - 1, cy1 = PIC_H - 1;
    memset(s_frame, 0, sizeof s_frame);
    for (const vdp1_cmdt_t *c = s_cmdts; (c->pair[0] & 0x80000000u) == 0u; c++) {
        const unsigned kind = (c->pair[0] >> 16) & 15u;
        if (kind == 8u) {
            cx0 = (int16_t)(c->pair[3] >> 16);
            cy0 = (int16_t)c->pair[3];
            cx1 = (int16_t)(c->pair[5] >> 16);
            cy1 = (int16_t)c->pair[5];
        }
        if (kind != 0u) continue;
        const bool clip = (c->pair[1] & 0x04000000u) != 0u;
        const uint8_t *const from = &g_sat.vdp1[(c->pair[2] >> 16) * 8u];
        const int w = (int)((c->pair[2] >> 8) & 63u) * 8, h = (int)(c->pair[2] & 255u);
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                const int sx = (int16_t)(c->pair[3] >> 16) + x, sy = (int16_t)c->pair[3] + y;
                if (sx < 0 || sx >= PIC_W || sy < 0 || sy >= PIC_H) continue;
                if (clip && (sx < cx0 || sx > cx1 || sy < cy0 || sy > cy1)) continue;
                const unsigned tx = (unsigned)((c->pair[0] & 0x00100000u) != 0u ? w - 1 - x : x);
                const unsigned ty = (unsigned)((c->pair[0] & 0x00200000u) != 0u ? h - 1 - y : y);
                const uint8_t dot = (from[(ty * (unsigned)w + tx) / 2u] >> ((tx & 1u) != 0u ? 0 : 4)) & 15u;
                if (dot != 0u) s_frame[sy][sx] = (uint16_t)(c->pair[1] + dot);
            }
        }
    }
}

static bool hidden(unsigned control, int x, int y) {
    const vdp2_registers_t *const r = &g_sat.regs;
    const bool in0 = x >= r->wpsx0 / 2 && x <= r->wpex0 / 2 && y >= r->wpsy0 && y <= r->wpey0;
    const bool in1 = x >= r->wpsx1 / 2 && x <= r->wpex1 / 2 && y >= r->wpsy1 && y <= r->wpey1;
    const bool on0 = (control & 2u) != 0u, on1 = (control & 8u) != 0u;
    const bool t0 = in0 != ((control & 1u) != 0u), t1 = in1 != ((control & 4u) != 0u);
    if (!on0 && !on1) return false;
    if ((control & 0x80u) != 0u) return (!on0 || t0) && (!on1 || t1);
    return (on0 && t0) || (on1 && t1);
}

/* One screen's dot: 0, or its priority (2, 3) in bits 8-9 and its colour. */
static unsigned screen_dot(unsigned n, int x, int y) {
    const vdp2_registers_t *const r = &g_sat.regs;
    const uint16_t control = n < 2u ? r->wctla : r->wctlb;
    if ((g_sat.disp & 1u << n) == 0u || hidden((n & 1u) != 0u ? control >> 8 : control & 255u, x, y)) return 0u;
    int32_t px = (g_sat.x[n] >> 16) + x, py = (g_sat.y[n] >> 16) + y;
    if (n < 2u && (r->scrctl & (n == 0u ? 0x0002u : 0x0200u)) != 0u) {
        const uint16_t *const at = n == 0u ? &r->lsta0u : &r->lsta1u;
        px += ((const int32_t *)(const void *)&g_sat.vdp2[(uint32_t)at[0] << 16 | at[1]])[y] >> 16;
    }
    if (n == 0u && (r->scrctl & 1u) != 0u) py += ((const int32_t *)g_sat.vcs)[(x + (px - x) % 8) / 8] >> 16;
    const uint16_t *const mp = &r->mpabn0 + 2u * n;
    const unsigned plane = (unsigned)((py >> 9 & 1) * 2 + (px >> 9 & 1));
    const unsigned page = (unsigned)((plane & 1u) != 0u ? mp[plane / 2u] >> 8 : mp[plane / 2u] & 255u);
    const uint32_t name = ((const uint32_t *)(const void *)&g_sat.vdp2[page << 14])[(py >> 3 & 63) * 64 + (px >> 3 & 63)];
    const unsigned tx = (unsigned)(px & 7) ^ ((name & 0x40000000u) != 0u ? 7u : 0u);
    const unsigned ty = (unsigned)(py & 7) ^ ((name & 0x80000000u) != 0u ? 7u : 0u);
    /* The renderer takes a character's number from its address's low 19 bits; the array is not aligned to them. */
    const uint32_t cell = ((name & 0x7FFFu) * 32u - (uint32_t)(uintptr_t)g_sat.vdp2) & 0x7FFFFu;
    const uint8_t dot = cell_dot(&g_sat.vdp2[cell], tx, ty);
    if (dot == 0u) return 0u;
    return ((name & 0x20000000u) != 0u ? 3u : 2u) << 8 | (name >> 16 & 0x7Fu) << 4 | dot;
}

static uint16_t saturn_dot(int x, int y) {
    unsigned best = 0u;
    if (s_frame[y][x] != 0u) best = ((s_frame[y][x] & 0x4000u) != 0u ? 4u : 2u) << 8 | (s_frame[y][x] & 255u);
    for (unsigned n = 0; n < 4u; n++) {
        const unsigned dot = screen_dot(n, x, y);
        if (dot >> 8 > best >> 8) best = dot; /* a tie keeps the one before */
    }
    return best == 0u ? s_back : g_sat.cram[best & 255u];
}

static void picture(unsigned long tick, bool original) {
    static uint8_t rgb[PIC_W * PIC_H * 3];
    static md_vdp_t ref;
    ref.vram = s_shadow.vram;
    memcpy(ref.cram, s_shadow.cram, sizeof s_shadow.cram);
    memcpy(ref.vsram, s_shadow.vsram, sizeof s_shadow.vsram);
    memcpy(ref.reg, s_shadow.reg, sizeof s_shadow.reg);
    md_render_frame_opts(&ref, rgb, original);
    if (s_files != NULL) {
        char path[512];
        snprintf(path, sizeof path, "%s/%s-%lu.ppm", s_files, original ? "original" : "smooth", tick);
        FILE *const f = fopen(path, "wb");
        if (f == NULL || fprintf(f, "P6\n320 224\n255\n") < 0 || fwrite(rgb, sizeof rgb, 1, f) != 1u || fclose(f) != 0) {
            perror(path);
            exit(1);
        }
    }
    draw_vdp1();
    unsigned bad = 0u;
    for (int y = 0; y < PIC_H; y++) {
        for (int x = 0; x < PIC_W; x++) {
            const uint8_t *const want = &rgb[(y * PIC_W + x) * 3];
            const uint16_t got = saturn_dot(x, y);
            bad += (got & 31u) != want[0] >> 3 || (got >> 5 & 31u) != want[1] >> 3 || (got >> 10 & 31u) != want[2] >> 3;
        }
    }
    s_pictures++;
    if (bad == 0u) return;
    s_wrong++;
    if (s_shown++ < 40u) {
        printf("tick %lu: %u dots of the %s picture differ (mode %02X, register 16 %02X)\n", tick, bad,
               original ? "Original" : "Smooth", g_wram[0xFF01], s_shadow.reg[16]);
    }
}

/*
 * What a frame's one picture could not show, counted over the whole run: Shadow/Highlight
 * or interlace (register 12), line interrupts (register 0 bit 4), and writes made with the
 * display on outside the VBlank handler, which on the Genesis can fall in the lit lines.
 */
static bool s_handler;
static unsigned long s_shadow_highlight, s_line_int, s_columns, s_lit[4], s_lit_tick[4];
static unsigned long s_now;
static void lit(unsigned kind) {
    if (s_handler || (s_shadow.reg[1] & 0x40u) == 0u) return;
    if (s_lit[kind]++ == 0u) s_lit_tick[kind] = s_now;
}
static void audit(void) {
    printf("audit: %lu Shadow/Highlight or interlace settings, %lu line interrupt settings, %lu column scroll settings; lit writes from the logic: "
           "%lu register (first at tick %lu), %lu colour (%lu), %lu vertical scroll (%lu), %lu scroll table (%lu)\n",
           s_shadow_highlight, s_line_int, s_columns, s_lit[0], s_lit_tick[0], s_lit[1], s_lit_tick[1], s_lit[2], s_lit_tick[2],
           s_lit[3], s_lit_tick[3]);
}

/* The game's events to the shadow and to the renderer. */
static void both_regs(void *c, uint8_t r, uint8_t v) {
    if (r == 12u && (v & 0x0Eu) != 0u) s_shadow_highlight++;
    if (r == 0u && (v & 0x10u) != 0u) s_line_int++;
    if (r == 11u && (v & 0x04u) != 0u) s_columns++;
    if (v != s_shadow.reg[r] && !(r == 1u && (v & 0x40u) == 0u)) lit(0u); /* not the display's own switch-off */
    vdp_shadow_regs(c, r, v);
    ev_regs(c, r, v);
}
/* `n` stores `inc` bytes apart from `d`: a lit write if one is in the line scroll table. */
static void lit_step(uint32_t d, uint32_t inc, uint32_t n) {
    for (uint32_t i = 0; i < n; i++) {
        const uint32_t a = (d + i * inc) & 0xFFFFu;
        if (a >= s_rng[1].lo && a < s_rng[1].hi) {
            lit(3u);
            return;
        }
    }
}
static void both_vram(void *c, uint16_t d, const uint8_t *b, uint32_t n) { if (ranges_met(d, d + n) & 2u) lit(3u); vdp_shadow_vram(c, d, b, n); ev_vram(c, d, b, n); }
static void both_cram(void *c, uint8_t i, const uint8_t *w, uint32_t n) { lit(1u); vdp_shadow_cram(c, i, w, n); ev_cram(c, i, w, n); }
static void both_vsram(void *c, uint8_t i, const uint8_t *w, uint32_t n) { lit(2u); vdp_shadow_vsram(c, i, w, n); ev_vsram(c, i, w, n); }
static void both_fill(void *c, uint16_t d, uint8_t b, uint32_t n, uint8_t inc) {
    lit_step(d, inc, n);
    vdp_shadow_fill(c, d, b, n, inc);
    ev_fill(c, d, b, n, inc);
}
static void both_copy(void *c, uint16_t d, uint16_t s, uint32_t n, uint8_t inc) {
    lit_step(d, inc, n);
    vdp_shadow_copy(c, d, s, n, inc);
    ev_copy(c, d, s, n, inc);
}
static void both_step(void *c, uint16_t d, uint8_t inc, const uint8_t *w, uint32_t n) {
    lit_step(d, inc, n);
    vdp_shadow_step(c, d, inc, w, n);
    ev_vram_step(c, d, inc, w, n);
}
/* Around the tick's VBlank handler. */
static void pictures_before(unsigned long tick) {
    sor2_vdp_port_flush();
    s_now = tick;
    s_handler = true;
}
/* The maps and line scroll tables on the screen: a build draws only into the other copy, as the picture still shows. */
static unsigned long s_torn;
static void build_unseen(void) {
    static uint8_t was[5][0x4000];
    const unsigned c = (g_sat.regs.mpabn0 >> 2) & 1u; /* the copy that the registers show */
    const void *const at[5] = { (const void *)MAP_A(c), (const void *)MAP_W(c), (const void *)MAP_B(c),
                                (const void *)(MAP_A(c) + WIDE), (const void *)(MAP_B(c) + WIDE) };
    const bool seen = g_sat.disp != 0u, lines = seen && (g_sat.regs.scrctl & 0x0202u) != 0u;
    static uint8_t line[2][4u * PIC_H];
    const uint16_t *const la = &g_sat.regs.lsta0u, *const lb = &g_sat.regs.lsta1u;
    const uint8_t *const table[2] = { &g_sat.vdp2[(uint32_t)la[0] << 16 | la[1]], &g_sat.vdp2[(uint32_t)lb[0] << 16 | lb[1]] };
    for (unsigned i = 0; lines && i < 2u; i++) memcpy(line[i], table[i], sizeof line[i]);
    for (unsigned i = 0; seen && i < 5u; i++) memcpy(was[i], at[i], sizeof was[i]);
    sor2_rnd_build();
    for (unsigned i = 0; seen && i < 5u; i++) s_torn += memcmp(was[i], at[i], sizeof was[i]) != 0;
    for (unsigned i = 0; lines && i < 2u; i++) s_torn += memcmp(line[i], table[i], sizeof line[i]) != 0;
}
static void pictures(unsigned long tick) {
    sor2_vdp_port_flush();
    s_handler = false;
    s_video.vblank_in++;
    build_unseen();
    if (tick % s_every != 0u) return;
    picture(tick, false);
    if (!s_display) return;
    sor2_rnd_set_original(true);
    build_sprites();
    picture(tick, true);
    sor2_rnd_set_original(false);
    build_sprites();
}

static sor2_vdp_sink_t picture_sink(void) {
    (void)vdp_shadow_sink(&s_shadow);
    sor2_rnd_init();
    return (sor2_vdp_sink_t){ both_regs, both_vram, both_cram, both_vsram, both_fill, both_copy, &s_shadow, both_step };
}
