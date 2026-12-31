#include "ui_shelf.h"

#include <stdio.h>
#include <string.h>

#include <yaul.h>

#include "sat_cd.h"
#include "sat_diag.h"
#include "sat_loading.h"
#include "sat_pak.h"
#include "sat_video.h"

/* --- COVERS.PAK (tools/pack/pack_gallery.py) --- */

#define PAK_ADDR  0x00200000UL
#define PAK_LIMIT (SAT_LOW_STREAM_ADDR - PAK_ADDR) /* 828 KiB: eight different editions take 796 */
#define FONT_ID   0x100u
#define ICONS_ID  0x101u
enum { FACE_FRONT, FACE_SPINE, FACE_BACK, FACES };
enum { ICON_LEFT = 9, ICON_RIGHT = 10, ICON_SOUND = 12, ICON_GALLERY = 13, ICON_LOCK = 14 };

static sat_spak_t s_pak;
static bool s_pak_ok; /* false: the boxes keep the covers they have */

static void (*s_also)(void);

void
ui_shelf_during_load(void (*also)(void))
{
    s_also = also;
}

/* sat_pak_read, with s_also's time inside the drive's. */
static bool
read_pak(const sat_pak_loc_t *loc)
{
    void (*const also)(void) = s_also;
    s_also = NULL;
    if (also != NULL) {
        const uint32_t sectors = sat_pak_sector_round(loc->size) / 2048u;
        const bool playing = sat_cd_play(loc->fad, sectors);
        also();
        uint32_t done = 0u;
        for (int got = 0; playing && got >= 0 && done < sectors; done += got > 0) {
            got = sat_cd_take((uint8_t *)PAK_ADDR + 2048u * done, SAT_CD_SILENCE, SAT_CD_SILENCE);
        }
        if (done == sectors) {
            return true;
        }
    }
    return sat_pak_read(loc->fad, loc->size, (void *)PAK_ADDR);
}

static const char *
load_pak(void)
{
    sat_pak_loc_t loc;
    s_pak_ok = false;
    if (!sat_pak_find("GALLERY/COVERS.PAK", &loc) || sat_pak_sector_round(loc.size) > PAK_LIMIT ||
        !read_pak(&loc)) {
        return "GALLERY/COVERS.PAK unreadable";
    }
    cpu_cache_purge();
    s_pak_ok = sat_spak_open(&s_pak, (const void *)PAK_ADDR, loc.size) == SAT_SPAK_OK;
    return s_pak_ok ? NULL : "GALLERY/COVERS.PAK damaged";
}

static const uint8_t *
entry(uint32_t id, uint32_t bytes)
{
    uint32_t size, shape;
    const uint8_t *const p = sat_spak_entry(&s_pak, id, &size, &shape);
    return p != NULL && size == bytes ? p : NULL;
}

/* --- VDP1 --- */

#define BOX_W 128
#define BOX_H 176
#define BOX_D 24
#define FRONT_BYTES (BOX_W * BOX_H * 2u)
#define SPINE_BYTES (BOX_D * BOX_H * 2u)
#define SLOT_BYTES  (2u * FRONT_BYTES + SPINE_BYTES)
#define SLOTS       (SHELF_GAMES + 1u) /* one to fill while three are shown */
#define UPLOAD_BYTES 4096u             /* a frame: 25 for a cover */

/* VRAM: 256 commands, the shade tables, the icons, the covers. */
#define V1_SHADES VDP1_VRAM(0x02000UL)
#define V1_ICONS  VDP1_VRAM(0x02800UL)
#define V1_SLOT(n) (VDP1_VRAM(0x05000UL) + (n) * SLOT_BYTES)
_Static_assert(0x05000u + SLOTS * SLOT_BYTES <= 0x80000u, "the covers fit VDP1 VRAM");

#define MAX_CMDS 48u
static vdp1_cmdt_t s_cmds[MAX_CMDS];
static unsigned s_ncmds;

static const uint32_t k_face_bytes[FACES] = { FRONT_BYTES, SPINE_BYTES, FRONT_BYTES };
static const uint32_t k_face_at[FACES] = { 0u, 2u * FRONT_BYTES, FRONT_BYTES };

static void
copy_longs(uint32_t dst, const uint8_t *src, uint32_t bytes)
{
    volatile uint32_t *d = (volatile uint32_t *)dst;
    const uint32_t *s = (const uint32_t *)(const void *)src;
    for (uint32_t i = 0; i < bytes / 4u; i++) {
        d[i] = s[i];
    }
}

static shelf_turn_t s_turn;
static struct { /* how far the copy of s_turn.wanted into s_turn.spare is */
    uint8_t face;
    uint32_t at;
} s_up;

static bool
have_cover(uint8_t edition)
{
    for (unsigned f = 0; f < FACES; f++) {
        if (entry((uint32_t)edition << 4 | f, k_face_bytes[f]) == NULL) {
            return false;
        }
    }
    return true;
}

/* At most `budget` bytes of the wanted cover into the free slot; true when it is all there. */
static bool
upload(uint32_t budget)
{
    while (s_up.face < FACES && budget != 0u) {
        const uint32_t size = k_face_bytes[s_up.face];
        const uint32_t left = size - s_up.at;
        const uint32_t n = left < budget ? left : budget;
        copy_longs(V1_SLOT(s_turn.spare) + k_face_at[s_up.face] + s_up.at,
            entry((uint32_t)s_turn.wanted << 4 | s_up.face, size) + s_up.at, n);
        budget -= n;
        s_up.at += n;
        if (s_up.at == size) {
            s_up.at = 0u;
            s_up.face++;
        }
    }
    return s_up.face == FACES;
}

static void
covers_frame(const shelf_t *s, bool copy)
{
    if (shelf_turn_want(&s_turn, s, s_pak_ok)) {
        s_up.face = 0u;
        s_up.at = 0u;
    }
    if (shelf_turn_step(&s_turn, s_turn.box != SHELF_NONE && copy && upload(UPLOAD_BYTES))) {
        sat_diag()->shelf_swaps++;
    }
}

static vdp1_cmdt_t *
add(void)
{
    vdp1_cmdt_t *const c = &s_cmds[s_ncmds];
    if (s_ncmds < MAX_CMDS - 1u) { /* keeps room for the end command */
        s_ncmds++;
    }
    memset(c, 0, sizeof(*c));
    return c;
}

void
ui_list_begin(void)
{
    const int16_vec2_t clip = INT16_VEC2_INITIALIZER(SAT_VIDEO_WIDTH - 1, SAT_VIDEO_HEIGHT - 1);
    s_ncmds = 0u;
    vdp1_cmdt_t *const c = add();
    vdp1_cmdt_system_clip_coord_set(c);
    vdp1_cmdt_param_vertex_set(c, CMDT_VTX_SYSTEM_CLIP, &clip);
    vdp1_cmdt_local_coord_set(add());
}

void
ui_rect(int16_t x, int16_t y, int16_t width, int16_t height, uint16_t colour)
{
    vdp1_cmdt_t *const c = add();
    vdp1_cmdt_draw_mode_t mode = { .raw = 0u };
    mode.bits.color_mode = CMDT_PMOD_CM_RGB_32768_COLORS;
    mode.bits.end_code_disable = 1;
    mode.bits.trans_pixel_disable = 1;
    vdp1_cmdt_polygon_set(c);
    c->cmd_colr = colour;
    c->cmd_pmod = mode.raw;
    c->cmd_xa = c->cmd_xd = x;
    c->cmd_xb = c->cmd_xc = (int16_t)(x + width - 1);
    c->cmd_ya = c->cmd_yb = y;
    c->cmd_yc = c->cmd_yd = (int16_t)(y + height - 1);
}

static void
icon(unsigned n, int16_t x, int16_t y)
{
    vdp1_cmdt_t *const c = add();
    vdp1_cmdt_draw_mode_t mode = { .raw = 0u };
    mode.bits.color_mode = CMDT_PMOD_CM_RGB_32768_COLORS;
    mode.bits.end_code_disable = 1;
    vdp1_cmdt_normal_sprite_set(c);
    c->cmd_pmod = mode.raw;
    vdp1_cmdt_param_char_base_set(c, V1_ICONS + 512u * n);
    vdp1_cmdt_param_size_set(c, 16u, 16u);
    c->cmd_xa = x;
    c->cmd_ya = y;
}

/* An upright edge of a box on the screen. */
typedef struct {
    int16_t x, top, bottom;
} edge_t;

/* One side of a box between two edges; not there when it faces away.
 * texture 0: the plain opening side. */
static void
side(const edge_t *l, const edge_t *r, uint32_t texture, unsigned width, int shade, bool mirrored)
{
    if (r->x <= l->x) {
        return;
    }
    vdp1_cmdt_t *const c = add();
    vdp1_cmdt_draw_mode_t mode = { .raw = 0u };
    mode.bits.color_mode = CMDT_PMOD_CM_RGB_32768_COLORS;
    mode.bits.end_code_disable = 1;
    mode.bits.cc_mode = CMDT_PMOD_CC_GOURAUD;
    if (texture != 0u) {
        vdp1_cmdt_distorted_sprite_set(c);
        vdp1_cmdt_param_char_base_set(c, texture);
        vdp1_cmdt_param_size_set(c, (uint16_t)width, BOX_H);
    } else {
        vdp1_cmdt_polygon_set(c);
        mode.bits.trans_pixel_disable = 1;
        c->cmd_colr = COLOR_RGB1555(1, 7, 7, 9).raw;
    }
    c->cmd_pmod = mode.raw;
    if (mirrored) {
        shade -= 9;
    }
    vdp1_cmdt_param_gouraud_base_set(c, V1_SHADES + 8u * (uint32_t)(shade < 0 ? 0 : shade));
    /* The floor's mirror image: from the foot down, a sixth as high. */
    c->cmd_xa = l->x;
    c->cmd_ya = mirrored ? (int16_t)(l->bottom + (l->bottom - l->top) / 6) : l->top;
    c->cmd_xb = r->x;
    c->cmd_yb = mirrored ? (int16_t)(r->bottom + (r->bottom - r->top) / 6) : r->top;
    c->cmd_xc = r->x;
    c->cmd_yc = (int16_t)(r->bottom + (mirrored ? 1 : 0));
    c->cmd_xd = l->x;
    c->cmd_yd = (int16_t)(l->bottom + (mirrored ? 1 : 0));
}

#define TURN   3072 /* angle units in a circle: 1,024 from box to box */
#define FOCAL  400
#define RING   163  /* depth of the ring the boxes stand on */
#define RING_X 230
#define NEAR_Z 555
#define EYE_Y  84

static int32_t s_cam;    /* the ring's angle */
static int32_t s_pan;    /* 0 shelf .. 16 launch card: the box moves left, the others out */
static uint32_t s_clock; /* frames */

static fix16_t
sine(int32_t a)
{
    return fix16_sin((fix16_t)((a % TURN) * 134)); /* 2 pi in 16.16 over TURN */
}

static void
box(const shelf_t *s, unsigned g, int32_t phi, bool mirrored)
{
    const int32_t depth = NEAR_Z + RING - ((sine(phi + TURN / 4) * RING) >> 16);
    const int32_t centre = ((sine(phi) * RING_X) >> 16) * (16 + 2 * s_pan) / 16;
    const int32_t yaw = TURN / 16 + (sine((int32_t)(s_clock * 16u)) * (TURN / 40) >> 16) +
        (int32_t)s_turn.spin[g] * (TURN / (int32_t)SHELF_SPIN_FRAMES);
    const fix16_t sn = sine(yaw), cs = sine(yaw + TURN / 4);
    static const int8_t corner[4][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, 1 } }; /* round from the front's left */
    edge_t e[4];
    for (unsigned i = 0; i < 4u; i++) {
        const int32_t x = corner[i][0] * BOX_W / 2, z = corner[i][1] * BOX_D / 2;
        const int32_t across = centre + ((x * cs + z * sn) >> 16);
        const int32_t away = depth + ((z * cs - x * sn) >> 16);
        const int32_t scale = (FOCAL << 12) / away;
        e[i].x = (int16_t)(160 - 5 * s_pan + ((across * scale) >> 12));
        e[i].top = (int16_t)(EYE_Y - ((BOX_H / 2 * scale) >> 12));
        e[i].bottom = (int16_t)(EYE_Y + ((BOX_H / 2 * scale) >> 12));
    }
    const int shade = 16 - (int)((depth - NEAR_Z) / 40) - (s->edition[g] == SHELF_NONE ? 5 : 0);
    const uint32_t tex = V1_SLOT(s_turn.slot[g]);
    side(&e[0], &e[1], tex + k_face_at[FACE_FRONT], BOX_W, shade, mirrored);
    side(&e[1], &e[2], 0u, BOX_D, shade - 3, mirrored);
    side(&e[2], &e[3], tex + k_face_at[FACE_BACK], BOX_W, shade, mirrored);
    side(&e[3], &e[0], tex + k_face_at[FACE_SPINE], BOX_D, shade - 3, mirrored);
    if (!mirrored && s->edition[g] == SHELF_NONE) {
        icon(ICON_LOCK, (int16_t)((e[0].x + e[1].x) / 2 - 8), EYE_Y - 8);
    }
}

/* `v` nearer to `to`, fast then slow. */
static int32_t
ease(int32_t v, int32_t to, int32_t least)
{
    const int32_t d = to - v;
    int32_t step = d / 6;
    if (step < least && step > -least) {
        step = d > least ? least : d < -least ? -least : d;
    }
    return v + step;
}

static void
boxes_frame(const shelf_t *s)
{
    const bool card = s->screen >= SHELF_CARD;
    int32_t d = ((int32_t)s->cursor * (TURN / 3) - s_cam) % TURN; /* the short way round */
    d = d > TURN / 2 ? d - TURN : d < -TURN / 2 ? d + TURN : d;
    s_cam = ease(s_cam, s_cam + d, 12);
    s_pan = ease(s_pan, card ? 16 : 0, 1);
    s_clock++;

    int32_t phi[SHELF_GAMES], near[SHELF_GAMES];
    uint8_t order[SHELF_GAMES] = { 0u, 1u, 2u };
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        phi[g] = (int32_t)g * (TURN / 3) - s_cam;
        near[g] = sine(phi[g] + TURN / 4);
    }
    for (unsigned i = 1; i < SHELF_GAMES; i++) { /* far to near */
        for (unsigned k = i; k > 0u && near[order[k]] < near[order[k - 1u]]; k--) {
            const uint8_t t = order[k];
            order[k] = order[k - 1u];
            order[k - 1u] = t;
        }
    }
    ui_list_begin();
    for (unsigned i = 0; i < SHELF_GAMES; i++) {
        box(s, order[i], phi[order[i]], true);
    }
    for (unsigned i = 0; i < SHELF_GAMES; i++) {
        box(s, order[i], phi[order[i]], false);
    }
    if (!card) {
        icon(ICON_LEFT, 12, EYE_Y - 8);
        icon(ICON_RIGHT, 292, EYE_Y - 8);
        icon(ICON_SOUND, 52, 187);
        icon(ICON_GALLERY, 180, 187);
    }
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG0, (fix16_t)((s_cam / 16 & 511) << 16));
}

/* --- VDP2: the city (NBG0) and the text (NBG1), 4-bit cells, two-word names --- */

#define V2_CITY_MAP  VDP2_VRAM_ADDR(0, 0)
#define V2_TEXT_MAP  VDP2_VRAM_ADDR(1, 0)
#define V2_CITY_CELL VDP2_VRAM_ADDR(2, 0)
#define V2_TEXT_CELL VDP2_VRAM_ADDR(3, 0)
#define V2_BACK      VDP2_VRAM_ADDR(3, 0x10000)
#define CELL_NO(addr) (((addr) & 0x7FFFFUL) / 32u)
/* The loading screen's cover: 16 x 22 cells of 32,768 colours, an empty one after them,
 * and their map. The bar's cells follow the font (sat_loading.h). */
#define V2_COVER_CELL VDP2_VRAM_ADDR(0, 0x8000)
#define V2_COVER_MAP  VDP2_VRAM_ADDR(1, 0x8000)
#define COVER_COLS (BOX_W / 8u)
#define COVER_ROWS (BOX_H / 8u)
_Static_assert(SAT_LOADING_BAR_CHARS == V2_TEXT_CELL + 32u * 2u * 96u, "the bar's cells follow the font");
_Static_assert(SAT_LOADING_BAR_PAL == PAL_BAR, "the bar is in the menu bar's colours");

enum { PAL_NEAR, PAL_FAR, PAL_NEAR_WET, PAL_FAR_WET, PALS = PAL_BAR + 1 }; /* then ui_shelf.h's text colours */
#define RGB(r, g, b) ((uint16_t)(0x8000u | (b) << 10 | (g) << 5 | (r)))
/* Colours 1-4. City: wall, lit window, neon, star. Text: letter, panel, shadow. */
static const uint16_t k_colours[PALS][4] = {
    { RGB(1, 1, 3), RGB(26, 20, 8), RGB(27, 5, 18), RGB(22, 22, 28) },
    { RGB(4, 3, 9), RGB(13, 10, 9), RGB(6, 12, 18), RGB(22, 22, 28) },
    { RGB(2, 2, 5), RGB(10, 7, 5), RGB(13, 3, 11), RGB(0, 0, 0) },
    { RGB(3, 2, 7), RGB(6, 5, 6), RGB(3, 6, 10), RGB(0, 0, 0) },
    { RGB(31, 31, 31), RGB(2, 2, 6), RGB(0, 0, 0), 0u },
    { RGB(17, 17, 21), RGB(2, 2, 6), RGB(0, 0, 0), 0u },
    { RGB(31, 27, 6), RGB(2, 2, 6), RGB(0, 0, 0), 0u },
    { RGB(31, 12, 9), RGB(2, 2, 6), RGB(0, 0, 0), 0u },
    { RGB(31, 29, 10), RGB(13, 3, 7), RGB(0, 0, 0), 0u },
};

#define COLS 40u
#define ROWS 28u
#define GLYPHS 96u /* then the same on a panel */
static uint32_t s_text[ROWS][COLS];
static uint32_t s_shown[ROWS][COLS];

void
ui_text_clear(void)
{
    for (unsigned r = 0; r < ROWS; r++) {
        for (unsigned c = 0; c < COLS; c++) {
            s_text[r][c] = CELL_NO(V2_TEXT_CELL); /* a space */
        }
    }
}

void
ui_put(unsigned row, unsigned col, unsigned pal, bool panel, const char *str)
{
    const uint32_t first = (uint32_t)pal << 16 | (CELL_NO(V2_TEXT_CELL) + (panel ? GLYPHS : 0u));
    for (; *str != '\0' && col < COLS; str++, col++) {
        s_text[row][col] = first + (uint8_t)*str - 0x20u;
    }
}

void
ui_centre(unsigned row, unsigned pal, const char *str)
{
    const size_t n = strlen(str);
    ui_put(row, n < COLS ? (unsigned)(COLS - n) / 2u : 0u, pal, false, str);
}

/* Not padded with printf: that made the shelf's longest frame about 600 ticks longer. */
void
ui_bar(unsigned row, unsigned col, unsigned width, unsigned pal, const char *str)
{
    for (unsigned c = col; c < col + width; c++) {
        s_text[row][c] = (uint32_t)pal << 16 | (CELL_NO(V2_TEXT_CELL) + GLYPHS);
    }
    ui_put(row, col + 1u, pal, true, str);
}

/* The panel at the right: 22 columns from 17, rows 3-25. */
#define PANEL_COL 17u
static void
panel_line(unsigned row, unsigned pal, const char *str)
{
    ui_bar(row, PANEL_COL, 22u, pal, str);
}

static void
draw_card(const shelf_t *s, const sat_save_t *save)
{
    const uint8_t ed = s->edition[s->cursor];
    char line[32], value[20];
    for (unsigned r = 3u; r <= 25u; r++) {
        panel_line(r, PAL_WHITE, "");
    }
    panel_line(4u, PAL_YELLOW, shelf_title(s->cursor, ed));
    if (s->screen == SHELF_SCORES) {
        (void)snprintf(line, sizeof(line), "HIGH SCORES - %s", shelf_region(ed));
        panel_line(6u, PAL_GREY, line);
        unsigned lines = 0u;
        for (unsigned n = 0; n < 10u; n++) {
            char score[24];
            if (shelf_score_line(save, ed, n, score)) {
                panel_line(9u + lines, lines % 2u == 0u ? PAL_WHITE : PAL_YELLOW, score);
                lines++;
            }
        }
        if (lines == 0u) {
            panel_line(9u, PAL_WHITE, "NONE SAVED YET");
        }
        panel_line(24u, PAL_GREY, "B: BACK");
        return;
    }
    if (s->screen == SHELF_REMAP) {
        bool optional;
        (void)snprintf(line, sizeof(line), "BUTTONS OF PORT %u", s->remap_port + 1u);
        panel_line(6u, PAL_GREY, line);
        panel_line(9u, PAL_WHITE, "PRESS A BUTTON FOR");
        panel_line(11u, PAL_BAR, shelf_remap_action(s, &optional));
        (void)snprintf(line, sizeof(line), "%u OF 8", s->remap_at + 1u);
        panel_line(14u, PAL_GREY, line);
        panel_line(22u, PAL_GREY, optional ? "START: NO BUTTON" : "");
        panel_line(24u, PAL_GREY, "LEFT: CANCEL");
        return;
    }
    unsigned at = 7u;
    for (unsigned r = 0; r < SHELF_ROW_COUNT; r++) {
        if (!shelf_row_shown(s, r)) {
            continue;
        }
        shelf_row_value(s, save, r, value);
        panel_line(at, r == s->row ? PAL_BAR : PAL_WHITE, shelf_row_name(r));
        ui_put(at, PANEL_COL + 13u, r == s->row ? PAL_BAR : PAL_WHITE, true, value);
        at += 2u;
    }
    panel_line(25u, PAL_GREY,
        s->row == SHELF_ROW_PORT1 || s->row == SHELF_ROW_PORT2 ? "A: BUTTONS  B: BACK" : "START: PLAY  B: BACK");
}

static void
draw_shelf(const shelf_t *s)
{
    const unsigned g = s->cursor;
    const bool tabs = s->screen == SHELF_TABS;
    char line[COLS + 1u];
    (void)snprintf(line, sizeof(line), "%s - %s", shelf_title(g, shelf_cover(s, g)),
        s->edition[g] != SHELF_NONE ? shelf_region(s->edition[g]) : "NOT ON THIS DISC");
    ui_centre(22u, s->edition[g] == SHELF_NONE ? PAL_GREY : tabs ? PAL_WHITE : PAL_YELLOW, line);
    ui_put(24u, 9u, tabs && s->tab == 0u ? PAL_YELLOW : PAL_GREY, false, "SOUND ROOM");
    ui_put(24u, 25u, tabs && s->tab == 1u ? PAL_YELLOW : PAL_GREY, false, "GALLERY");
}

void
ui_text_show(void)
{
    for (unsigned r = 0; r < ROWS; r++) {
        if (memcmp(s_text[r], s_shown[r], sizeof(s_text[r])) != 0) {
            memcpy(s_shown[r], s_text[r], sizeof(s_shown[r]));
            (void)sat_video_queue((volatile void *)(V2_TEXT_MAP + 256u * r), s_shown[r], sizeof(s_shown[r]));
        }
    }
}

static struct {
    shelf_t shelf;
    sat_save_t save;
    const char *note, *warning;
} s_told; /* what the text on the screen was made from */

/* True when the text had to be made again. */
static bool
text_frame(const shelf_t *s, const sat_save_t *save, const char *note, const char *warning)
{
    if (memcmp(&s_told.shelf, s, sizeof(*s)) == 0 && memcmp(&s_told.save, save, sizeof(*save)) == 0 &&
        s_told.note == note && s_told.warning == warning) {
        return false;
    }
    memcpy(&s_told.shelf, s, sizeof(*s));
    memcpy(&s_told.save, save, sizeof(*save));
    s_told.note = note;
    s_told.warning = warning;
    ui_text_clear();
    if (warning != NULL) {
        ui_centre(2u, PAL_RED, warning);
    }
    if (s->screen >= SHELF_CARD) {
        draw_card(s, save);
    } else {
        ui_centre(1u, PAL_WHITE, "STREETS OF RAGE COLLECTION");
        draw_shelf(s);
    }
    if (s->message != NULL || note != NULL) {
        ui_centre(26u, PAL_RED, s->message != NULL ? s->message : note);
    } else if (s->screen < SHELF_CARD) {
        ui_centre(26u, PAL_GREY, "LEFT RIGHT: CHOOSE  A: OPEN  Y: MUSIC");
    }
    ui_text_show();
    return true;
}

/* A fixed pseudo-random sequence: the same city at every boot. */
static uint32_t
next_random(uint32_t *state)
{
    *state = *state * 1103515245u + 12345u;
    return *state >> 16 & 0x7FFFu;
}

static void
put_cell(uint32_t at, const uint8_t pixel[8][8])
{
    for (unsigned y = 0; y < 8u; y++) {
        uint32_t row = 0u;
        for (unsigned x = 0; x < 8u; x++) {
            row = row << 4 | pixel[y][x];
        }
        MEMORY_WRITE(32, at + 4u * y, row);
    }
}

/* Cells: 0 empty, 1 wall, 2-9 windows, 10 a star. */
#define CITY_ROWS 17u /* the ground line, y 136; the wet street mirrors the rows above it */
static void
draw_city(void)
{
    uint32_t seed = 1991u;
    for (unsigned n = 0; n <= 10u; n++) {
        uint8_t px[8][8];
        memset(px, n == 0u || n == 10u ? 0 : 1, sizeof(px));
        if (n == 10u) {
            px[3][4] = 4u;
        } else if (n >= 2u) {
            for (unsigned w = 0; w < 4u; w++) {
                const uint32_t v = next_random(&seed) % 8u;
                const uint8_t colour = v < 3u ? 2u : v == 3u ? 3u : 1u;
                for (unsigned y = 0; y < 2u; y++) {
                    px[1u + 4u * (w / 2u) + y][1u + 4u * (w % 2u)] = colour;
                    px[1u + 4u * (w / 2u) + y][2u + 4u * (w % 2u)] = colour;
                }
            }
        }
        put_cell(V2_CITY_CELL + 32u * n, px);
    }
    unsigned near_top = 10u, far_top = 6u, near_left = 0u, far_left = 0u;
    for (unsigned c = 0; c < 64u; c++) {
        if (near_left-- == 0u) {
            near_top = 9u + next_random(&seed) % 7u;
            near_left = 2u + next_random(&seed) % 4u;
        }
        if (far_left-- == 0u) {
            far_top = 5u + next_random(&seed) % 7u;
            far_left = 1u + next_random(&seed) % 4u;
        }
        for (unsigned r = 0; r < 64u; r++) {
            const bool wet = r >= CITY_ROWS;
            const unsigned up = wet ? 2u * CITY_ROWS - 1u - r : r;
            uint32_t cell = 0u, pal = PAL_NEAR;
            if (r >= CITY_ROWS + 9u) {
                cell = 0u;
            } else if (up >= near_top) {
                cell = 2u + (c * 5u + up * 3u) % 8u;
            } else if (up >= far_top) {
                cell = 2u + (c * 3u + up * 7u) % 8u;
                pal = PAL_FAR;
            } else if (!wet && next_random(&seed) % 9u == 0u) {
                cell = 10u;
            }
            MEMORY_WRITE(32, V2_CITY_MAP + 4u * (64u * r + c),
                (wet ? 1u << 31 | (pal + PAL_NEAR_WET) << 16 : pal << 16) | (CELL_NO(V2_CITY_CELL) + cell));
        }
    }
    /* The back screen, a colour a line: night sky, then the street. */
    for (unsigned y = 0; y < SAT_VIDEO_HEIGHT; y++) {
        const unsigned ground = 8u * CITY_ROWS;
        const uint16_t colour = y < ground ? RGB(1u + y * 9u / ground, 1u + y * 3u / ground, 6u + y * 6u / ground)
                                           : RGB(5u - (y - ground) / 22u, 2u, 8u - (y - ground) / 18u);
        MEMORY_WRITE(16, V2_BACK + 2u * y, colour);
    }
    vdp2_regs_get()->bktau = (uint16_t)(0x8000u | ((V2_BACK & 0x7FFFFUL) >> 17));
    vdp2_regs_get()->bktal = (uint16_t)((V2_BACK & 0x1FFFFUL) >> 1);
}

static void
draw_font(const uint8_t *font)
{
    for (unsigned g = 0; g < 2u * GLYPHS; g++) {
        const uint8_t *const bits = font + 8u * (g % GLYPHS);
        const uint8_t paper = g < GLYPHS ? 0u : 2u;
        uint8_t px[8][8];
        for (unsigned y = 0; y < 8u; y++) {
            for (unsigned x = 0; x < 8u; x++) {
                const bool ink = (bits[y] >> (7u - x) & 1u) != 0u;
                const bool shadow = paper == 0u && x > 0u && y > 0u && (bits[y - 1u] >> (8u - x) & 1u) != 0u;
                px[y][x] = ink ? 1u : shadow ? 3u : paper;
            }
        }
        put_cell(V2_TEXT_CELL + 32u * g, px);
    }
    for (unsigned full = 0; full <= 8u; full++) { /* the loading bar's, `full` pixels of it */
        uint8_t px[8][8];
        for (unsigned y = 0; y < 8u; y++) {
            for (unsigned x = 0; x < 8u; x++) {
                px[y][x] = y == 0u || y == 7u ? 0u : x < full ? 1u : 2u;
            }
        }
        put_cell(SAT_LOADING_BAR_CHARS + 32u * full, px);
    }
}

static void
cell_layer(vdp2_scrn_t screen, vdp2_scrn_ccc_t colours, vdp2_vram_t map, vdp2_vram_t cells, uint8_t priority)
{
    const vdp2_scrn_cell_format_t f = {
        .scroll_screen = screen,
        .cc_count = colours,
        .character_size = 1,
        .pnd_size = 2,
        .auxiliary_mode = 0,
        .plane_size = 1,
        .cp_table = cells,
        .color_palette = VDP2_CRAM_MODE_0_OFFSET(0, 0, 0),
        .map_bases.plane_a = map,
        .map_bases.plane_b = map,
        .map_bases.plane_c = map,
        .map_bases.plane_d = map,
    };
    vdp2_scrn_cell_format_set(&f);
    vdp2_scrn_priority_set(screen, priority);
    vdp2_scrn_scroll_x_set(screen, FIX16(0));
    vdp2_scrn_scroll_y_set(screen, FIX16(0));
}

static void
setup_video(const uint8_t *font, const uint8_t *icons)
{
    const vdp2_vram_ctl_t ctl = {
        .coefficient_table = VDP2_VRAM_CTL_COEFFICIENT_TABLE_VRAM,
        .vram_mode = VDP2_VRAM_CTL_MODE_PART_BANK_BOTH,
    };
#define RW VDP2_VRAM_CYCP_CPU_RW
/* No access before the CPU's slots, as the VDP2 manual's section 3.3 asks. */
#define NA VDP2_VRAM_CYCP_NO_ACCESS
#define BANK(name, cell) \
    { .t0 = (name), .t1 = NA, .t2 = RW, .t3 = RW, .t4 = (cell), .t5 = NA, .t6 = RW, .t7 = RW }
    const vdp2_vram_cycp_t cycp = { .pt = {
        BANK(VDP2_VRAM_CYCP_PNDR_NBG0, RW),
        BANK(VDP2_VRAM_CYCP_PNDR_NBG1, RW),
        BANK(RW, VDP2_VRAM_CYCP_CHPNDR_NBG0),
        BANK(RW, VDP2_VRAM_CYCP_CHPNDR_NBG1),
    } };
#undef BANK
#undef NA
#undef RW
    vdp2_vram_control_set(&ctl); /* which clears a bit of the colour RAM's mode */
    vdp2_cram_mode_set(1); /* Yaul's own: a game's start sets it again under the loading screen (sat_loading_take checks) */
    vdp2_vram_cycp_set(&cycp);
    for (unsigned p = 0; p < PALS; p++) {
        for (unsigned i = 0; i < 4u; i++) {
            MEMORY_WRITE(16, VDP2_CRAM_MODE_0_OFFSET(0, p, i + 1u), k_colours[p][i]);
        }
    }
    draw_city();
    draw_font(font);
    for (unsigned i = 0; i < 64u * 64u; i++) {
        MEMORY_WRITE(32, V2_TEXT_MAP + 4u * i, CELL_NO(V2_TEXT_CELL));
    }
    cell_layer(VDP2_SCRN_NBG0, VDP2_SCRN_CCC_PALETTE_16, V2_CITY_MAP, V2_CITY_CELL, 1u);
    cell_layer(VDP2_SCRN_NBG1, VDP2_SCRN_CCC_PALETTE_16, V2_TEXT_MAP, V2_TEXT_CELL, 6u);
    vdp2_sprite_priority_set(0, 3);
    vdp2_scrn_display_set(VDP2_SCRN_NBG0_DISP | VDP2_SCRN_NBG1_DISP);

    /* Sprite pixels are colours here, not palette codes (sat_video_init's). */
    const vdp1_env_t env = {
        .bpp = VDP1_ENV_BPP_16,
        .rotation = VDP1_ENV_ROTATION_0,
        .color_mode = VDP1_ENV_COLOR_MODE_RGB_PALETTE,
        .sprite_type = 0,
        .erase_points = { { 0, 0 }, { SAT_VIDEO_WIDTH, SAT_VIDEO_HEIGHT } },
    };
    vdp1_env_set(&env);
    for (unsigned n = 0; n < 32u; n++) { /* shade n: 16 leaves a picture as it is */
        const uint32_t two = (uint32_t)RGB(n, n, n) << 16 | RGB(n, n, n);
        MEMORY_WRITE(32, V1_SHADES + 8u * n, two);
        MEMORY_WRITE(32, V1_SHADES + 8u * n + 4u, two);
    }
    copy_longs(V1_ICONS, icons, 8192u);
    sat_video_vdp1_at_commit();
}

/* --- frames --- */

static uint16_t s_t0;      /* timer at the frame's start: the last commit's return */
static uint32_t s_vblank;  /* VBlank count then */
static uint32_t s_dropped; /* v1_dropped then */

void
ui_frame_start(void)
{
    s_t0 = cpu_frt_count_get();
    s_vblank = sat_video_stats()->vblank_in;
}

const char *
ui_shelf_reload(void)
{
    const char *const problem = load_pak();
    sat_video_wait_vblank(); /* the read ends anywhere in a frame, and a late plot would run into the next */
    ui_frame_start();
    return problem;
}

const char *
ui_shelf_init(const shelf_t *s)
{
    const uint32_t v0 = sat_video_stats()->vblank_in;
    const char *const problem = load_pak();
    if (problem != NULL) {
        return problem;
    }
    const uint8_t *const font = entry(FONT_ID, 8u * GLYPHS);
    const uint8_t *const icons = entry(ICONS_ID, 8192u);
    for (uint8_t e = 0; e < SAT_EDITIONS; e++) {
        if (font == NULL || icons == NULL || !have_cover(e)) {
            return "GALLERY/COVERS.PAK incomplete";
        }
    }
    setup_video(font, icons);
    for (unsigned g = 0; g < SHELF_GAMES; g++) {
        s_turn.spare = s_turn.slot[g] = (uint8_t)g;
        s_turn.wanted = s_turn.edition[g] = shelf_cover(s, g);
        s_up.face = 0u;
        s_up.at = 0u;
        (void)upload(SLOT_BYTES);
    }
    s_turn.spare = SHELF_GAMES;
    s_turn.box = SHELF_NONE;
    s_cam = (int32_t)s->cursor * (TURN / 3);
    ui_frame_start();
    sat_diag()->shelf_load_vblanks = s_vblank - v0;
    return NULL;
}

void
ui_commit(ui_counts_t *n)
{
    const sat_video_stats_t *const v = sat_video_stats();
    memset(&s_cmds[s_ncmds], 0, sizeof(s_cmds[0]));
    vdp1_cmdt_end_set(&s_cmds[s_ncmds++]);
    const uint32_t ends = v->v1_ends;
    sat_video_commit(s_cmds, (uint16_t)s_ncmds);
    /* All of the frame but the commit's waits: the VBlank's work is in it. */
    const uint32_t ticks = (uint16_t)(cpu_frt_count_get() - s_t0) - v->wait_ticks;
    if (ticks > n->ticks_max) {
        n->ticks_max = ticks;
        n->ticks_tick = sat_diag()->script_tick;
    }
    const uint32_t missed = v->vblank_in - s_vblank - 1u;
    n->frames++;
    n->late += missed;
    n->v1_dropped += v->v1_dropped - s_dropped;
    s_dropped = v->v1_dropped;
    if (v->v1_ends != ends) {
        const sat_video_mark_t *const m = &v->v1_end[v->v1_ends % SAT_VIDEO_V1_ENDS];
        const uint32_t line = (m->vblank - s_vblank) * 263u + (m->vcnt + 263u - SAT_VIDEO_HEIGHT) % 263u;
        if (line > n->v1_line_max) {
            n->v1_line_max = line;
        }
    }
    ui_frame_start();
}

void
ui_shelf_frame(const shelf_t *s, const sat_save_t *save, const char *note, const char *warning)
{
    covers_frame(s, !text_frame(s, save, note, warning)); /* not both in one frame */
    boxes_frame(s);
    ui_commit((ui_counts_t *)&sat_diag()->shelf_frames);
}

void
ui_shelf_redraw(void)
{
    memset(&s_told, 0xFF, sizeof(s_told)); /* no shelf looks like this */
}

/* --- the loading screen: the cover (NBG0), the text and the bar (NBG1), the city (NBG3) --- */

static vdp2_registers_t s_shelf_regs;

static void
draw_cover(const uint8_t *cover)
{
    const uint32_t empty = V2_COVER_CELL + 128u * COVER_COLS * COVER_ROWS;
    for (unsigned i = 0; i < 64u * 64u; i++) {
        MEMORY_WRITE(32, V2_COVER_MAP + 4u * i, CELL_NO(empty));
    }
    for (unsigned r = 0; r < COVER_ROWS; r++) {
        for (unsigned c = 0; c < COVER_COLS; c++) {
            const uint32_t cell = V2_COVER_CELL + 128u * (COVER_COLS * r + c);
            for (unsigned y = 0; y < 8u; y++) {
                copy_longs(cell + 16u * y, cover + 2u * (BOX_W * (8u * r + y) + 8u * c), 16u);
            }
            MEMORY_WRITE(32, V2_COVER_MAP + 4u * (64u * (r + 1u) + (COLS - COVER_COLS) / 2u + c), CELL_NO(cell));
        }
    }
}

void
ui_loading_show(uint8_t edition, uint32_t bytes)
{
    const uint8_t *const cover = s_pak_ok ? entry((uint32_t)edition << 4 | FACE_FRONT, FRONT_BYTES) : NULL;
    if (cover == NULL) {
        return; /* the shelf stays, then black */
    }
    draw_cover(cover);
    s_shelf_regs = *vdp2_regs_get();
    /* 32,768 colours take four reads of the cells a cell; the name reads come first, the
     * others where the manual's table 3.4 allows them after a name read at T0 or T1. The game
     * reads the note (bank A1) while the picture is shown: the CPU has slots too. */
#define NA VDP2_VRAM_CYCP_NO_ACCESS
#define COVER VDP2_VRAM_CYCP_CHPNDR_NBG0
#define RW VDP2_VRAM_CYCP_CPU_RW
    const vdp2_vram_cycp_t cycp = { .pt = {
        { .t0 = VDP2_VRAM_CYCP_PNDR_NBG3, .t1 = NA, .t2 = NA, .t3 = RW, .t4 = COVER, .t5 = COVER, .t6 = COVER, .t7 = COVER },
        { .t0 = VDP2_VRAM_CYCP_PNDR_NBG0, .t1 = VDP2_VRAM_CYCP_PNDR_NBG1, .t2 = NA, .t3 = RW, .t4 = NA, .t5 = NA, .t6 = NA, .t7 = NA },
        { .t0 = NA, .t1 = RW, .t2 = RW, .t3 = RW, .t4 = VDP2_VRAM_CYCP_CHPNDR_NBG3, .t5 = NA, .t6 = NA, .t7 = NA },
        { .t0 = NA, .t1 = RW, .t2 = RW, .t3 = RW, .t4 = NA, .t5 = VDP2_VRAM_CYCP_CHPNDR_NBG1, .t6 = NA, .t7 = NA },
    } };
#undef RW
#undef COVER
#undef NA
    vdp2_vram_cycp_set(&cycp);
    cell_layer(VDP2_SCRN_NBG0, VDP2_SCRN_CCC_RGB_32768, V2_COVER_MAP, V2_COVER_CELL, 5u);
    cell_layer(VDP2_SCRN_NBG3, VDP2_SCRN_CCC_PALETTE_16, V2_CITY_MAP, V2_CITY_CELL, 1u);
    vdp2_scrn_scroll_x_set(VDP2_SCRN_NBG3, (fix16_t)((s_cam / 16 & 511) << 16));
    vdp2_scrn_display_set(VDP2_SCRN_NBG0_DISP | VDP2_SCRN_NBG1_DISP | VDP2_SCRN_NBG3_DISP);

    ui_text_clear();
    ui_centre(24u, PAL_YELLOW, shelf_title(shelf_game_of(edition), edition));
    ui_put(SAT_LOADING_ROW, 8u, PAL_WHITE, false, "LOADING");
    for (unsigned c = 0; c < SAT_LOADING_BAR_CELLS; c++) {
        s_text[SAT_LOADING_ROW][SAT_LOADING_BAR_COL + c] = (uint32_t)PAL_BAR << 16 | CELL_NO(SAT_LOADING_BAR_CHARS);
    }
    ui_text_show();
    sat_video_wait_vblank(); /* the cover's copy ends anywhere in a frame, and a late plot would leave the boxes a frame longer */
    ui_list_begin(); /* no boxes */
    memset(&s_cmds[s_ncmds], 0, sizeof(s_cmds[0]));
    vdp1_cmdt_end_set(&s_cmds[s_ncmds++]);
    sat_video_commit(s_cmds, (uint16_t)s_ncmds);
    sat_loading_begin(bytes);
}

void
ui_loading_hide(void)
{
    if (!sat_loading_up()) {
        return;
    }
    sat_loading_cancel();
    *vdp2_regs_get() = s_shelf_regs;
    memset(s_shown, 0xFF, sizeof(s_shown)); /* the bar moved behind this copy */
    ui_shelf_redraw();
}
