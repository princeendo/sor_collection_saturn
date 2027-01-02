/* States of the kinds that $013F86 handles, and the picture that the stage shows through.
 * +$00 is an object's state, +$0E its frame (bit 0: looks right), +$3C its height, +$40 and
 * +$44 its place, +$CE a step within the state, +$D0 a time, +$D8 whom it is after. */
#include "sor3_b027.h"
#include "sor3_b002.h"
#include "sor3_b004.h"
#include "sor3_b008.h"
#include "sor3_b009.h"
#include "sor3_b010.h"
#include "sor3_b013.h"

enum { CAMERA = 0xFFF710, COLOURS = 0xFFFA20, COLOURS_KEPT = 0xFFFAA0, COLOURS_NEW = 0xFFF500 };
enum { FADE_WAIT = 0xFFF50B, FADE_DONE = 0xFFF50C };
/* Where the picture is drawn next, as an object's +$40 and +$44. */
enum { NEXT_X = 0xFFF802, NEXT_Y = 0xFFF806 };

static void set_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) | bits); }
static void clear_bits(uint32_t at, uint8_t bits) { sor3_w8(at, sor3_r8(at) & (uint8_t)~bits); }
static void frame(uint32_t object, uint16_t now) {
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | now);
}
static void add(uint32_t at, uint16_t by) { sor3_w16(at, (uint16_t)(sor3_r16(at) + by)); }
/* One down; true below 0. */
static bool run_out(uint32_t at) {
    add(at, 0xFFFFu);
    return (sor3_r16(at) & 0x8000u) != 0u;
}
/* Whether the object is between two places, counted from the picture's left side. */
static bool across(uint32_t object, uint16_t from, uint16_t to) {
    const int16_t x = (int16_t)sor3_r16(object + 0x40u);
    const uint16_t camera = sor3_r16(CAMERA);
    return (int16_t)(uint16_t)(camera + from) <= x && (int16_t)(uint16_t)(camera + to) >= x;
}
static void other_tiles(uint32_t object) {
    clear_bits(object + 0x1Eu, 0x80u);
    sor3_w16(object + 0x0Au, 0x2187u);
}

/* A line of colours that are all red: $000E. */
SOR3_ADDR(k_red, 0x015C88, 0x016ADA, 0x015C88);

/* @routine $015B4A
 * Fly after him: where the picture is to be next. Outside the picture that is over. */
void sor3_foe_15b4a(uint32_t object, sor3_seen_t *seen) {
    (void)sor3_target_219f4(object, seen);
    if (!across(object, 0xFFD0u, 0x160u)) {
        sor3_w8(FADE_WAIT, 0u);
        sor3_w8(FADE_DONE, 0u);
        set_bits(object + 0x1Eu, 0x82u);
        frame(object, 2u);
        sor3_w16(object + 0x0Au, 0x247Au);
        sor3_w16(object, 0x64u);
        sor3_w8(object + 0xC3u, 0u);
        sor3_copy32(SOR3_ED(k_red), COLOURS);
        sor3_w8(COLOURS_NEW, 1u);
        return;
    }
    uint16_t way = (seen->way & 2u) != 0u ? 8u : 0u;
    if (seen->x < 0xA0u) {
        const uint16_t ahead = (sor3_r8(object + 0x0Fu) & 1u) != 0u ? 0xFF60u : 0xA0u;
        seen->x = (uint16_t)(sor3_r16(seen->who + 0x40u) + ahead);
        seen->y = sor3_r16(seen->who + 0x44u);
        sor3_w8(0xFFF515, 1u);
        sor3_look_place_21aba(object, seen);
        way = sor3_way_round_21ca4(seen);
    }
    sor3_w16(object + 0xD2u, way);
    const uint32_t other = sor3_r32(object + 0xD8u);
    const uint16_t to = (uint16_t)(sor3_r16(other + 0x40u) - sor3_r16(object + 0x40u));
    const uint16_t his = sor3_r16(other + 0x0Eu);
    const bool faced = (his & 1u) == to >> 15;
    sor3_w16(object + 0xD6u, faced && (his & 0xFFFEu) == 0x36u ? 0x3Cu : 0x20u);
    (void)sor3_steer_21afa(object);
    sor3_w32(NEXT_X, sor3_r32(object + 0x40u) + sor3_r32(object + 0x50u));
    sor3_w32(NEXT_Y, sor3_r32(object + 0x44u) + sor3_r32(object + 0x54u));
    sor3_w32(object + 0x50u, 0u);
    sor3_w32(object + 0x54u, 0u);
}

/* @routine $015C60 */
void sor3_foe_15c60(uint32_t object) {
    if (!sor3_fade_21330(SOR3_ED(k_red), COLOURS, 2u)) return;
    sor3_w8(FADE_WAIT, 0u);
    sor3_w8(FADE_DONE, 0u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w16(object, 0x50u);
}

/* @routine $015CA8 */
void sor3_foe_15ca8(uint32_t object) {
    if (!sor3_fade_21330(COLOURS_KEPT, COLOURS, 2u)) return;
    sor3_w16(object + 0xD0u, 8u);
    sor3_w8(0xFFF801, 0u);
    sor3_w16(object, 0x52u);
}

/* @routine $015E5A
 * When his time is over he walks on, if +$CD is 2, or jumps straight up. */
void sor3_foe_15e5a(uint32_t object) {
    if (!run_out(object + 0xD0u)) return;
    if (sor3_r8(object + 0xCDu) == 2u) {
        sor3_w8(0xFFDFFD, 0u);
        sor3_w8(0xFFE0FD, 0u);
        set_bits(object + 0xDEu, 0x10u);
        sor3_foe_walk_14af8(object);
        sor3_w16(object + 0xCEu, 0x0Du);
        return;
    }
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0xBCu, 0u - (1u << 14));
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w32(object + 0x4Cu, 0u - (6u << 16));
    set_bits(object + 0x5Au, 0x90u);
    clear_bits(object + 0x1Eu, 0x22u);
    sor3_sound_queue(0x341u);
    sor3_w16(object + 0x0Eu, 4u);
    other_tiles(object);
    sor3_w16(object, 0x5Cu);
}

/* @routine $015EDA
 * The jump, until he is far enough down on the screen. */
void sor3_foe_15eda(uint32_t object) {
    if ((sor3_r8(object + 0x1Eu) & 1u) != 0u) {
        frame(object, 8u);
        other_tiles(object);
    }
    (void)sor3_foe_fall_165a6(object);
    if ((sor3_r8(object + 0x4Cu) & 0x80u) != 0u) return;
    const uint16_t line = (uint16_t)(sor3_r16(object + 0x44u) + sor3_r16(object + 0x3Cu));
    if (sor3_r8(object + 0xCDu) == 1u ? line <= 0x64u : (int16_t)line <= 0x88) return;
    clear_bits(object + 0x1Eu, 0x20u);
    sor3_sound_queue(0x342u);
    frame(object, 0x34u);
    other_tiles(object);
    sor3_w16(object, 0x5Eu);
}

/* @routine $016156
 * A part that flies off; outside the picture it is gone, and the one at +$7A counts it. */
void sor3_foe_16156(uint32_t object) {
    if ((int16_t)sor3_r16(object + 0x44u) <= -0x40 || !across(object, 0xFFC0u, 0x180u)) {
        add(sor3_r16_address(object + 0x7Au) + 0xCCu, 1u);
        sor3_object_end_21572(object);
        return;
    }
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    sor3_w32(object + 0x54u, sor3_r32(object + 0x4Cu));
}

/* @routine $01619C
 * The one that the parts fly from: when five are gone two waits follow, then its end. */
void sor3_foe_1619c(uint32_t object) {
    enum { NOISE = 0xFFF676 };
    switch (sor3_index(0x0161A4u, sor3_r16(object + 0xCEu), 2u, 3u)) {
    case 0u:
        if (run_out(NOISE)) {
            sor3_w16(NOISE, 0x18u);
            sor3_sound_queue(0xFF0230u);
        }
        if (sor3_r16(object + 0xCCu) != 5u) return;
        break;
    case 1u:
        if (!run_out(object + 0xD0u)) return;
        sor3_w8(0xFF8816, 1u);
        break;
    default:
        if (!run_out(object + 0xD0u)) return;
        sor3_w8(0xFFF60D, 1u);
        sor3_object_end_21572(object);
        return;
    }
    add(object + 0xCEu, 2u);
    sor3_w16(object + 0xD0u, 0x46u);
}

/* @routine $016208
 * Go along beside the one at +$B2 and be drawn, as long as he is in the state $26. */
void sor3_foe_16208(uint32_t object) {
    enum { QUEUE = 0xFFDE00, QUEUE_SIZE = 0xFFF624 };
    const uint32_t with = sor3_r16_address(object + 0xB2u);
    if (sor3_r16(with) != 0x26u) {
        sor3_object_end_21572(object);
        return;
    }
    sor3_w16(object + 0x40u, (uint16_t)(sor3_r16(with + 0x40u) + sor3_r16(object + 0x38u)));
    sor3_w16(QUEUE + (uint32_t)(int16_t)sor3_r16(QUEUE_SIZE), (uint16_t)object);
    add(QUEUE_SIZE, 2u);
}

/* @routine $01661A
 * Start a jump with three speeds: across, up, and what is added to that one each frame. */
void sor3_foe_jump_1661a(uint32_t object, uint32_t speeds) {
    if ((sor3_r8(object + 0xC6u) & 0x40u) == 0u) sor3_face_target_210bc(object);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    const uint8_t *const three = sor3_data(speeds, 12u);
    uint32_t aside = sor3_be32(three);
    sor3_w32(object + 0x4Cu, sor3_be32(three + 4));
    sor3_w32(object + 0xBCu, sor3_be32(three + 8));
    if ((sor3_r8(object + 0xC6u) & 0x20u) != 0u) aside -= 0x8000u;
    if ((sor3_r8(object + 0x0Fu) & 1u) != 0u) aside = 0u - aside;
    sor3_w32(object + 0x48u, aside);
}

/* The shapes' dots, in six pieces, and where each goes. */
SOR3_ADDR_ALL(k_dots_1, 0x151DA6);
SOR3_ADDR_ALL(k_dots_2, 0x1525C6);
SOR3_ADDR_ALL(k_dots_3, 0x152E06);
SOR3_ADDR_ALL(k_dots_4, 0x153686);
SOR3_ADDR_ALL(k_dots_5, 0x153E86);
SOR3_ADDR_ALL(k_dots_6, 0x154666);
enum { SHAPE_1 = 0xFFAD00, SHAPE_2 = 0xFFB520, SHAPE_3 = 0xFFBD60, SHAPE_4 = 0xFFC5E0, SHAPE_5 = 0xFFCE00,
       SHAPE_6 = 0xFFD600, SHAPES_END = 0xFFDE00 };
enum { STAGE_CELLS = 0xFF0000, MAP = 0xFF7000, MAP_ROW = 0xC0 };
/* His frame record meanwhile. */
SOR3_ADDR(k_shape_look, 0x015216, 0x016068, 0x015216);

static void variables_clear(void) {
    for (uint32_t i = 0u; i < 0x80u; i += 4u) sor3_w32(NEXT_X + i, 0u);
}

/* @routine $016E72
 * Make ready: the shapes' dots, and the map, three blocks of 32 x 32 cells side by side as the
 * places of their tiles. */
void sor3_shape_start_16e72(uint32_t object) {
    static const uint32_t k_pieces[6][3] = {
        {SHAPE_1, k_dots_1, 0x207u}, {SHAPE_2, k_dots_2, 0x20Fu}, {SHAPE_3, k_dots_3, 0x21Fu},
        {SHAPE_4, k_dots_4, 0x207u}, {SHAPE_5, k_dots_5, 0x1FFu}, {SHAPE_6, k_dots_6, 0x1FFu},
    };
    variables_clear();
    for (uint32_t i = 0u; i < 6u; i++) {
        (void)sor3_tiles_mask_170ca(k_pieces[i][0], k_pieces[i][1], (uint16_t)k_pieces[i][2]);
    }
    for (uint32_t block = 0u; block < 3u; block++) {
        for (uint32_t i = 0u; i < 0x400u; i++) {
            const uint16_t cell = sor3_r16(STAGE_CELLS + 0x800u * block + 2u * i);
            sor3_w16(MAP + 0x40u * block + MAP_ROW * (i / 32u) + 2u * (i % 32u), (uint16_t)((cell & 0x7FFu) << 5));
        }
    }
    sor3_w32(NEXT_X, sor3_r32(object + 0x40u));
    sor3_w32(NEXT_Y, sor3_r32(object + 0x44u));
    sor3_copy32(COLOURS, COLOURS_KEPT);
    sor3_copy32(0xFFFA40u, COLOURS);
    sor3_w8(COLOURS_NEW, 1u);
    clear_bits(object + 0x58u, 0x80u);
    sor3_w32(object + 0x78u, SOR3_ED(k_shape_look));
    sor3_w16(object + 0x0Eu, sor3_r16(object + 0x0Eu) | 1u);
    clear_bits(object + 0x1Eu, 0x10u);
}

/* For the other shapes: how many longwords less one the first and the second half of a piece
 * have; where each goes; and where it comes from, if he looks left or right. */
SOR3_ADDR(k_first_halves, 0x017068, 0x017EBA, 0x017068);
SOR3_ADDR(k_second_halves, 0x017074, 0x017EC6, 0x017074);
SOR3_ADDR(k_piece_places, 0x017080, 0x017ED2, 0x017080);
SOR3_ADDR(k_pieces_left, 0x017098, 0x017EEA, 0x017098);
SOR3_ADDR(k_pieces_right, 0x0170B0, 0x017F02, 0x0170B0);

/* @routine $016F90
 * The same bit by bit: clear the shapes, then half a piece each time, six pieces. The original
 * takes the second half's length from a place twice as far on, for the third to the sixth piece
 * out of the next table: $FF. Its clearing stores twelve registers at once, one of them not
 * cleared (`left`). */
void sor3_shape_step_16f90(uint32_t object, uint32_t left) {
    enum { GOES_TO = 0xFFF826, COMES_FROM = 0xFFF82A, CLEARED = 0x30F0 };
    const uint32_t step = sor3_index(0x016F98u, sor3_r16(object + 0xCEu), 2u, 4u);
    const uint16_t piece = sor3_r16(object + 0xD0u);
    const uint32_t place = (uint32_t)(int16_t)piece;
    if (step == 0u) {
        variables_clear();
        add(object + 0xCEu, 2u);
        sor3_w16(object + 0xD0u, 0u);
        sor3_copy32(COLOURS, COLOURS_KEPT);
        for (uint32_t i = 4u; i <= CLEARED; i += 4u) sor3_w32(SHAPES_END - i, i % 48u == 4u ? left : 0u);
    } else if (step == 1u) {
        if (piece == 0x18u) {
            add(object + 0xCEu, 4u);
            return;
        }
        add(object + 0xCEu, 2u);
        const uint32_t pieces = (sor3_r8(object + 0x0Fu) & 1u) != 0u ? SOR3_ED(k_pieces_right) : SOR3_ED(k_pieces_left);
        const uint32_t from = sor3_be32(sor3_data(pieces + place, 4u));
        const uint32_t to = sor3_be32(sor3_data(SOR3_ED(k_piece_places) + place, 4u));
        const uint32_t size = sor3_tiles_mask_170ca(to, from, sor3_be16(sor3_data(SOR3_ED(k_first_halves) + piece / 2u, 2u)));
        sor3_w32(GOES_TO, to + size);
        sor3_w32(COMES_FROM, from + size);
    } else if (step == 2u) {
        const uint16_t last = sor3_be16(sor3_data(SOR3_ED(k_second_halves) + place, 2u));
        (void)sor3_tiles_mask_170ca(sor3_r32(GOES_TO), sor3_r32(COMES_FROM), last);
        add(object + 0xCEu, 0xFFFEu);
        add(object + 0xD0u, 4u);
    }
}

/* How many columns less one the second half of each of his frames has. */
SOR3_ADDR(k_rest_columns, 0x017618, 0x01846A, 0x017618);

/* @routine $017342
 * The second half of the picture; then he is where it was made for. The first one ($017242) left
 * its place at $FFF826, in the order of the registers D1 to D7, A0 to A2 and A4 to A6. */
void sor3_shape_rest_17342(uint32_t object) {
    enum { D2 = 0xFFF82A, D3 = 0xFFF82E, D7 = 0xFFF83E, A0 = 0xFFF842, A1 = 0xFFF846, A2 = 0xFFF84A, A6 = 0xFFF856 };
    enum { DOTS = 0xFFF818, FRAME = 0xFFF872, RECORD = 0xFFF878, RECORD_PLACE = 0xFFF87E };
    const uint32_t eighths = sor3_index(0x017366u, sor3_r16(DOTS) >> 3, 1u, 4u);
    const uint32_t bits = sor3_r32(D7);
    const uint32_t turn = (eighths & 1u) != 0u ? 16u * ((eighths + 1u) / 2u) - bits : 8u * eighths + bits;
    sor3_fill_t fill = {sor3_r32(A0), sor3_r32(A1), sor3_r32(A2), sor3_r32(A6), sor3_r32(D2), sor3_r32(D3)};
    const uint32_t which = (uint32_t)(int16_t)(uint16_t)(2u * sor3_r16(FRAME));
    sor3_shape_fill(&fill, sor3_be16(sor3_data(SOR3_ED(k_rest_columns) + which, 2u)), turn);
    sor3_w32(object + 0x40u, sor3_r32(NEXT_X));
    sor3_w32(object + 0x44u, sor3_r32(NEXT_Y));
    sor3_w32(object + 0x12u, sor3_r32(RECORD));
    sor3_w16(object + 0x1Cu, sor3_r16(RECORD_PLACE));
    set_bits(object + 0x1Eu, 0x20u);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0x16u) - 1u);
    sor3_w16(object + 0x16u, left == 0u ? 1u : left);
}

/* @routine $017DD0
 * @routine $017DD4
 * @routine $017DE8 */
uint32_t sor3_part_record_17dd0(uint32_t part) { return sor3_part_record(part); }
