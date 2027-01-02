/* Pictures of Japan's opening, three parts of the opening's and the players' screens, and two
 * routines of objects that no route ran. */
#include "sor3_b026.h"
#include "sor3_b001.h"
#include "sor3_b002.h"
#include "sor3_b003.h"
#include "sor3_b004.h"
#include "sor3_b007.h"
#include "sor3_b008.h"

SOR3_COLD_CODE

/* By kind, the number of the sound of a fighter who goes down; by the way he goes, a frame for who
 * struck him, and one for himself. */
SOR3_ADDR_ALL(k_jp_cries, 0x011434);
SOR3_ADDR_ALL(k_jp_holder_frames, 0x011514);
SOR3_ADDR_ALL(k_jp_own_frames, 0x01151C);

/* @routine JP $0113A6
 * A player who was struck while the object at +$C4 is his: he has no energy left, falls, or both
 * change their frames by where the blow came from. Only JP $010DDA calls it, and nothing leads there. */
void sor3_jp_struck_113a6(uint32_t object) {
    const uint8_t flags = sor3_r8(object + 0x58u);
    if ((flags & 4u) == 0u) return;
    sor3_w8(object + 0x6Fu, sor3_r8(object + 0x6Fu) & 1u);
    sor3_w8(object + 0x58u, flags & 0xDBu);
    sor3_w16(object + 0x10u, 0xFFFFu);
    const uint16_t blow = sor3_r16(object + 0x36u);
    const int8_t energy = (int8_t)sor3_r8(object + 0x6Cu), force = (int8_t)(blow & 0x3Fu);
    sor3_w8(object + 0x6Cu, (uint8_t)(energy - force));
    if (energy <= force) {
        const uint32_t kind = sor3_r16(object + 0x0Cu);
        sor3_sound_queue(0xD00200u | *sor3_data(k_jp_cries + kind / 2u, 1u));
        sor3_w8(object + 0x58u, 0u);
        sor3_w16(object + 0x8Cu, 3u);
        sor3_w32(object + 0x4Cu, 0xFFFAC400u);
        sor3_w16(object + 0x0Eu, 0x15u);
        sor3_w16(object, 6u);
        sor3_w16(object + 0x36u, 0u);
        return;
    }
    if ((flags & 0x40u) != 0u) {
        sor3_w16(object + 0x0Eu, 0x15u);
        sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x3Fu);
        sor3_w8(object + 0x6Fu, 0u);
        sor3_w8(object + 0x89u, 0u);
        sor3_w16(object, 0x0Au);
        sor3_w16(object + 0x8Cu, 2u);
        sor3_w32(object + 0x4Cu, 0xFFFAC400u);
        sor3_w16(object + 0x36u, 0u);
        return;
    }
    const uint32_t striker = sor3_r16_address(object + 0x60u), held = sor3_r32(object + 0xC4u);
    const uint16_t his = sor3_r16(striker + 0x40u), mine = sor3_r16(object + 0x40u);
    const int32_t nearer = sor3_jp_depth_1150a(object, striker);
    uint32_t way;
    if (his < mine) {
        way = nearer < 0 ? 0u : 1u;
    } else if (his == mine && nearer == 0 && (object & 0xFFFFu) == 0xDF00u) {
        way = 2u;
    } else {
        way = nearer < 0 ? 2u : 3u;
    }
    sor3_w8(object + 0xCBu, (uint8_t)way);
    sor3_w16(held, 2u);
    sor3_w16(held + 0x0Eu, sor3_be16(sor3_data(k_jp_holder_frames + 2u * way, 2u)));
    sor3_w16(object, 4u);
    if (blow != 0u) {
        sor3_w16(object + 0x0Eu, 0x35u);
        sor3_w16(object + 0xF4u, 0u);
        sor3_w16(object + 0x36u, 0u);
        return;
    }
    sor3_w16(object + 0xF4u, 0x0Cu);
    sor3_w16(object + 0x0Eu, sor3_be16(sor3_data(k_jp_own_frames + 2u * way, 2u)));
    sor3_w16(held + 0x0Eu, 9u);
}

/* @routine $0118A2
 * A life for a player, with its sound. */
void sor3_life_118a2(uint32_t player) {
    sor3_w16(player + 0x8Au, (uint16_t)(sor3_r16(player + 0x8Au) + 1u));
    sor3_sound_queue(0x400348u);
}

/* @routine $011C44
 * A thing's last frames: it is drawn only while bit 0 of $FFF608 is set. */
void sor3_thing_blink_11c44(uint32_t object) {
    sor3_w16(object + 0x6Au, (uint16_t)(sor3_r16(object + 0x6Au) - 1u));
    if ((sor3_r16(object + 0x6Au) & 0x8000u) != 0u) {
        sor3_thing_free_11dea(object);
    } else if ((sor3_r8(0xFFF608) & 1u) == 0u) {
        sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) & 0xEFu);
    }
}

/* Two lines of colours that Japan's opening goes to. */
SOR3_ADDR_ALL(k_jp_colours, 0x049134);

/* @routine JP $013C0A */
void sor3_jp_colours_13c0a(void) {
    sor3_copy32(k_jp_colours, 0xFFFA40u);
    sor3_copy32(k_jp_colours, 0xFFFA60u);
    sor3_w8(0xFFF500, 1u);
}

/* Cells that were unpacked before, and commands for the VDP that say where on a plane they go. */
enum { CELLS = 0xFF0000, CELLS_2 = 0xFF2000, CELLS_4 = 0xFF4000, CELLS_5 = 0xFF5000 };
#define UPPER 0x45040003u
#define LOWER 0x63040003u
#define WHOLE 0x65040003u
/* In work RAM: a picture's width less one, its place, how far both planes are scrolled across and
 * up, and whether the first picture is done. */
enum { WIDTH = 0xFFF68A, PLACE = 0xFFF68C, ACROSS = 0xFFF690, UP = 0xFFF694, DONE = 0xFFF527 };

/* @routine JP $013F2E */
void sor3_jp_picture_13f2e(void) {
    sor3_tile_sets(0x2Bu);
    sor3_jp_rows_1439e(CELLS, UPPER, 0x13u, 0x23u);
    sor3_dev_write(SOR3_VDP_CTRL, 0x40200000u, 4u);
    sor3_vdp_fill32(0x11111111u);
    sor3_jp_rows_1439e(CELLS_2, LOWER, 0x15u, 0x23u);
}

/* @routine JP $013F84 */
void sor3_jp_picture_13f84(void) {
    sor3_tile_sets(0x2Cu);
    sor3_jp_fill_143be(0u, LOWER, 0x15u, 0x23u);
}

/* @routine JP $013FBC */
void sor3_jp_picture_13fbc(void) {
    sor3_tile_sets(0x2Du);
    sor3_jp_fill_143be(0u, UPPER, 0x13u, 0x23u);
}

/* @routine JP $013FDA */
void sor3_jp_picture_13fda(void) { sor3_jp_rows_1439e(CELLS, WHOLE, 0x1Bu, 0x23u); }

/* @routine JP $013FF4 */
void sor3_jp_picture_13ff4(void) { sor3_tile_sets(0x25u); }

static void scroll_up(void) {
    sor3_dev_write(SOR3_VDP_CTRL, 0x40000010u, 4u);
    sor3_dev_write(SOR3_VDP_DATA, sor3_r32(UP), 4u);
}

/* @routine JP $013FFE */
void sor3_jp_picture_13ffe(void) {
    scroll_up();
    sor3_jp_rows_1439e(CELLS_4, sor3_r32(PLACE), 0x0Eu, sor3_r16(WIDTH));
}

/* @routine JP $01402E */
void sor3_jp_picture_1402e(void) { sor3_tile_sets(0x2Eu); }

/* @routine JP $014038 */
void sor3_jp_picture_14038(void) {
    sor3_jp_fill_143be(0u, WHOLE, 0x1Bu, 0x23u);
    sor3_jp_fill_143be(0u, 0x440A0003u, 0x0Eu, 0x1Eu);
    sor3_jp_rows_1439e(CELLS_2, 0x640A0003u, 0x0Eu, 0x1Eu);
}

/* @routine JP $01407A */
void sor3_jp_picture_1407a(void) { sor3_tile_sets(0x22u); }

/* @routine JP $014084 */
void sor3_jp_picture_14084(void) {
    if (sor3_r8(DONE) == 0u) {
        sor3_w8(DONE, 1u);
        scroll_up();
    }
    sor3_jp_rows_1439e(CELLS_4, sor3_r32(PLACE), 0x0Eu, sor3_r16(WIDTH));
    sor3_jp_rows_1439e(CELLS_5, 0x44A80003u, 0x0Eu, sor3_r16(WIDTH));
    sor3_dev_write(SOR3_VDP_CTRL, 0x7C000002u, 4u);
    sor3_dev_write(SOR3_VDP_DATA, sor3_r32(ACROSS), 4u);
    sor3_w32(ACROSS, 0u);
}

/* @routine JP $014140 */
void sor3_jp_picture_14140(void) { sor3_tile_sets(0x24u); }

/* @routine JP $0144A0
 * Show the opening's four objects and end the list of sprites behind them. */
void sor3_jp_objects_144a0(void) {
    for (uint32_t object = 0xFFFFEB80u; object < 0xFFFFED80u; object += 0x80u) {
        sor3_animate(object);
        sor3_object_draw(object);
    }
    const uint32_t end = 0xFFF200u + (uint32_t)(int16_t)(uint16_t)(sor3_r16(0xFFF606) << 3);
    sor3_w32(end, 0u);
    sor3_w32(end + 4u, 0u);
}

/* @routine $013BB8
 * The sound that goes with the steps 2 to 7 of $FFF6A8. */
void sor3_sound_13bb8(void) {
    if (sor3_r16(0xFFF6B0) != 0u) return;
    const uint32_t step = sor3_index(0x013BCCu, sor3_r16(0xFFF6A8), 1u, 14u);
    if (step >= 2u && step < 8u) sor3_sound_queue(0x0F7F0390u);
}

/* @routine $013C88
 * A row of nine cells: the list has the command for the VDP, then the cells. */
uint32_t sor3_cells_13c88(uint32_t list, uint16_t add) {
    return sor3_cells_add(list + 4u, sor3_be32(sor3_data(list, 4u)), 0u, 8u, add);
}

/* The colours of the screen where the players are chosen: as usual, and with a certain button held. */
SOR3_ADDR(k_choice_colours, 0x013E98, 0x014D38, 0x013E98);
SOR3_ADDR(k_choice_colours_held, 0x04A92E, 0x000846, 0x04A92E);

/* @routine $013E68 */
void sor3_colours_13e68(void) {
    enum { CHOICE = 0xFFF61E, HELD = 0xFFFF1A };
    const bool held = (sor3_r8(0xFFF70A) & 0x10u) != 0u;
    sor3_w16(HELD, held ? 0xFFFFu : 0u);
    if (held && sor3_r16(CHOICE) != 4u) sor3_w16(CHOICE, 0u);
    (void)sor3_colours(held ? SOR3_ED(k_choice_colours_held) : SOR3_ED(k_choice_colours));
}
