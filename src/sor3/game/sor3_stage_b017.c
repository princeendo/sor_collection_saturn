/* Pieces of the stages. $FF8880 and $FF8890 are how far the two planes have moved across, $FF8884
 * and $FF8894 how far up; eight above each lies its speed. */
#include <string.h>

#include "sor3_b017.h"

enum { VDP_DATA = 0xC00000, VDP_COMMAND = 0xC00004 };
enum { NEAR_X = 0xFF8880, NEAR_Y = 0xFF8884, FAR_X = 0xFF8890, FAR_Y = 0xFF8894, SPEED = 8 };
enum { SHAKES = 0xFF881D, SHAKE_TIME = 0xFF881C, OTHER_WAY = 0xFF88EE, CAMERA_SPEED = 0xFFF70C };

/* One plane's step in a shake. It does not go below 0. `scroll` is what the VDP gets. */
static void shake_plane(uint32_t place, uint32_t scroll) {
    const uint32_t to = sor3_r32(place) + sor3_r32(place + SPEED);
    sor3_w32(place, to);
    if ((to & 0x80000000u) != 0u) {
        sor3_w32(place, 0u);
        sor3_w32(place + SPEED, 0u);
    }
    sor3_w16(scroll, sor3_r16(place));
}

/* After a shake: a plane that did not move before goes back to a whole tile. */
static void settle_plane(uint32_t place, uint32_t scroll) {
    sor3_w16(place, sor3_r16(place) & 0xFFF8u);
    sor3_w16(scroll, sor3_r16(scroll) & 0xFFF8u);
}

SOR3_ADDR(k_shake_speeds, 0x03282A, 0x033AE0, 0x03282A);

/* @routine $0326F8
 * Shake the picture: 14 frames up and down by 2, or 30 by the speeds of a table. */
void sor3_shake(void) {
    const uint8_t kind = sor3_r8(SHAKES);
    if (kind == 0u) return;
    const bool near_moved = sor3_r32(NEAR_Y + SPEED) != 0u;
    const bool far_moved = sor3_r32(FAR_Y + SPEED) != 0u;
    const uint8_t time = (uint8_t)(sor3_r8(SHAKE_TIME) + 1u);
    sor3_w8(SHAKE_TIME, time);
    if ((int8_t)time >= (kind == 2u ? 0x1F : 0x0F)) {
        sor3_w8(SHAKES, 0u);
        sor3_w8(SHAKE_TIME, 0u);
        sor3_w32(NEAR_Y + SPEED, 0u);
        sor3_w32(FAR_Y + SPEED, 0u);
        if (!near_moved) settle_plane(NEAR_Y, 0xFF9202);
        if (!far_moved) settle_plane(FAR_Y, 0xFF9200);
        return;
    }
    uint32_t speed = (time & 2u) != 0u ? 2u << 16 : 0u - (2u << 16);
    if (kind == 2u) speed = sor3_be32(sor3_data(SOR3_ED(k_shake_speeds) + 4u * (uint8_t)(time - 1u), 4u));
    sor3_w32(NEAR_Y + SPEED, speed);
    sor3_w32(FAR_Y + SPEED, speed);
    shake_plane(NEAR_Y, 0xFF9202);
    shake_plane(FAR_Y, 0xFF9200);
}

/* @routine $0328A2 */
void sor3_no_way_back(void) {
    if (sor3_r8(OTHER_WAY) == 0u && (int32_t)sor3_r32(CAMERA_SPEED) < 0) sor3_w32(CAMERA_SPEED, 0u);
}

/* @routine $0328B6 */
void sor3_no_way_on(void) {
    if (sor3_r8(OTHER_WAY) == 0u && (int32_t)sor3_r32(CAMERA_SPEED) > 0) sor3_w32(CAMERA_SPEED, 0u);
}

/* @routine $0328CE
 * Make an object the sign that shows the way on: to the right, or left ($FF8822). */
void sor3_go_sign_start(uint32_t object) {
    const bool left = sor3_r8(0xFF8822) != 0u;
    sor3_w16(object, 2u);
    sor3_w16(object + 0x40u, left ? 0x50u : 0xF0u);
    sor3_w16(object + 0x44u, 0x50u);
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x3Cu, 0u);
    sor3_w16(object + 0x0Au, 0x869Eu);
    sor3_w16(object + 0x0Cu, 0xC8u);
    sor3_w16(object + 0x0Eu, left ? 1u : 0u);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x1Au);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
    sor3_w16(object + 0x78u, sor3_r16(0xFFF710));
    sor3_w8(0xFF8821, 1u);
    sor3_w16(object + 0x7Cu, 0u);
}

/* @routine $032944
 * The sign: it comes and slides for 24 of 32 frames, and begins anew as long as the picture has
 * not moved. */
void sor3_go_sign(uint32_t object) {
    if (sor3_r16(0xFFF710) != sor3_r16(object + 0x78u)) sor3_w8(0xFF8821, 0u);
    uint16_t time = (uint16_t)(sor3_r16(object + 0x7Cu) + 1u);
    if (sor3_r8(0xFF8821) != 0u && time == 0xC0u) time = 0u;
    sor3_w16(object + 0x7Cu, time);
    const uint8_t flags = sor3_r8(object + 0x1Eu);
    if (time == 0xC0u) {
        sor3_w8(0xFF8822, 0u);
        sor3_w16(object, 0u);
        sor3_w8(object + 0x1Eu, flags & 0xEFu);
        return;
    }
    const bool left = sor3_r8(0xFF8822) != 0u;
    if ((time & 0x18u) == 0u) {
        sor3_w8(object + 0x1Eu, flags & 0xEFu);
        sor3_w16(object + 0x40u, left ? 0x50u : 0xF0u);
        return;
    }
    sor3_w8(object + 0x1Eu, flags | 0x10u);
    const int16_t x = (int16_t)(uint16_t)(sor3_r16(object + 0x40u) + (left ? 0xFFFEu : 2u));
    sor3_w16(object + 0x40u, (uint16_t)(left ? (x > 0x30 ? x : 0x30) : (x < 0x110 ? x : 0x110)));
}

/* Stop a plane at an end of the way. */
static void stop_plane(uint32_t place, bool both, uint16_t end) {
    sor3_w32(NEAR_X + SPEED, 0u);
    sor3_w32(FAR_X + SPEED, 0u);
    if (both) {
        sor3_w32(NEAR_X, (uint32_t)end << 16);
        place = FAR_X;
    }
    sor3_w32(place, (uint32_t)end << 16);
}

/* The way ends at $FF8862 and $FF8864. $FF881E: the second is reached. */
static void way_ends(uint32_t place, uint32_t speed, bool both) {
    const uint16_t first = sor3_r16(0xFF8862);
    if ((int16_t)sor3_r16(place) <= (int16_t)first && (int32_t)sor3_r32(speed) <= 0) stop_plane(place, both, first);
    const uint16_t last = sor3_r16(0xFF8864);
    if ((int16_t)sor3_r16(place) < (int16_t)last) return;
    sor3_w8(0xFF881E, 1u);
    if ((int32_t)sor3_r32(speed) >= 0) stop_plane(place, both, last);
}

/* @routine $0329E4 */
void sor3_way_ends(uint32_t place, uint32_t speed) { way_ends(place, speed, false); }

/* @routine $032A36
 * The same, and it puts both planes there. */
void sor3_way_ends_both(uint32_t place, uint32_t speed) { way_ends(place, speed, true); }

/* The VDP's command for the next cell of a map 64 wide: at the end of a line to its start. */
static uint32_t next_cell(uint32_t command) {
    const uint32_t next = command + (2u << 16);
    return ((next ^ command) & 0x800000u) != 0u ? command & 0xFF80FFFFu : next;
}

/* And for the cell below, of 32 lines. */
static uint32_t next_line(uint32_t command) { return (command + 0x800000u) & 0xEFFFFFFFu; }

static void put_cell(uint32_t command, uint16_t cell) {
    sor3_dev_write(VDP_COMMAND, command, 4u);
    sor3_dev_write(VDP_DATA, cell, 2u);
}

/* A cell in front, with the palette line for now ($FF8829). */
static uint16_t in_front(uint32_t cell) {
    return (uint16_t)(cell | (sor3_r8(0xFF8829) != 0u ? 0xA000u : 0x8000u));
}

/* @routine $03345C
 * Where the cell for a place in a stage's map lies. The map is of blocks of 32 by 32 cells; `block`
 * is at the first block's entry, 16 a line, and gets the address of the one that was found. */
uint32_t sor3_block_cell(uint16_t x, uint16_t y, uint32_t *block) {
    const uint16_t entry = (uint16_t)(2u * (x >> 8) + ((uint32_t)(y >> 8) << 5));
    *block += (uint32_t)(int32_t)(int16_t)entry;
    return (0xFFu << 16 | sor3_r16(*block)) + 2u * (x >> 3 & 31u) + 64u * (y >> 3 & 31u);
}

/* @routine $033494
 * A line of one cell, 41 wide. */
void sor3_line_fill(uint32_t command, uint16_t cell) {
    for (uint32_t i = 0u; i < 41u; i++, command = next_cell(command)) put_cell(command, in_front(cell));
}

/* @routine $0334D2
 * A column of one cell, 32 high. */
void sor3_column_fill(uint32_t command, uint16_t cell) {
    for (uint32_t i = 0u; i < 32u; i++, command = next_line(command)) put_cell(command, in_front(cell));
}

/* @routine $033502
 * 41 cells of a stage's map, from `cell` in `block` on to the right. */
void sor3_line_blocks(uint32_t command, uint32_t cell, uint32_t block) {
    for (uint32_t i = 0u; i < 41u; i++, command = next_cell(command)) {
        put_cell(command, sor3_r16(cell));
        cell += 2u;
        if ((cell & 0x3Fu) != 0u) continue;
        block += 2u;
        cell = (0xFFu << 16 | sor3_r16(block)) + ((cell - 0x40u) & 0x7FFu);
    }
}

/* @routine $03355E
 * 19 cells of it downwards. */
void sor3_column_blocks(uint32_t command, uint32_t cell, uint32_t block, uint16_t x) {
    for (uint32_t i = 0u; i < 19u; i++, command = next_line(command)) {
        put_cell(command, sor3_r16(cell));
        cell += 0x40u;
        if (((cell ^ (cell - 0x40u)) & 0x800u) == 0u) continue;
        block += 0x20u;
        cell = (0xFFu << 16 | sor3_r16(block)) + 2u * (x >> 3 & 31u);
    }
}

/* @routine $0335AA
 * A line of 38 cells of the cartridge. Returns where the next line lies. */
uint32_t sor3_line_cells(uint32_t command, uint32_t from, uint16_t add) {
    const uint8_t *const cells = sor3_data(from, 76u);
    for (uint32_t i = 0u; i < 38u; i++, command = next_cell(command)) {
        put_cell(command, in_front((uint16_t)(sor3_be16(cells + 2u * i) + add + 1u)));
    }
    return from + 76u;
}

SOR3_ADDR(k_dissolve, 0x0338D6, 0x034B8A, 0x0338D6);

/* @routine $03389E
 * Put tiles over others, but for the dots of a mask, one for each step ($FF8825). */
void sor3_tiles_dissolve(uint32_t from, uint32_t to, uint16_t tiles) {
    const uint8_t *const masks = sor3_data(SOR3_ED(k_dissolve) + 32u * sor3_r8(0xFF8825), 32u);
    for (uint32_t at = 0u; at < 32u * (tiles + 1u); at += 4u) {
        const uint32_t mask = sor3_be32(masks + (at & 31u));
        sor3_w32(to + at, (sor3_r32(to + at) & mask) | (sor3_r32(from + at) & ~mask));
    }
}

SOR3_ADDR(k_colours_35290, 0x0352E6, 0x0365C4, 0x0352E6);

/* @routine $035290
 * Two colours that change every fourth frame, in eight steps. */
void sor3_colours_35290(void) {
    const uint8_t frame = sor3_r8(0xFF8804);
    if (frame == 0u) {
        uint8_t step = (uint8_t)(sor3_r8(0xFF8805) + 1u);
        if (step == 8u) step = 0u;
        sor3_w8(0xFF8805, step);
        sor3_w8(0xFFF500, 1u);
        sor3_w32(0xFFFA5C, sor3_be32(sor3_data(SOR3_ED(k_colours_35290) + 4u * step, 4u)));
    }
    sor3_w8(0xFF8804, frame == 3u ? 0u : (uint8_t)(frame + 1u));
}

SOR3_ADDR(k_colours_35306, 0x035384, 0x036662, 0x035384);

/* @routine $035306
 * Two palette lines of three sets, each where a part of the stage begins. */
void sor3_colours_35306(void) {
    switch (sor3_r16(NEAR_X) >> 3) {
    case 0x80u:
        sor3_w8(0xFF8808, 0u);
        sor3_w16(0xFFFA00, 0x0A46u);
        break;
    case 0xA0u: sor3_w8(0xFF8808, 0x40u); break;
    case 0xC0u: sor3_w8(0xFF8808, 0x80u); break;
    default: return;
    }
    sor3_w8(0xFFF500, 1u);
    memcpy(&g_wram[0xFA40], sor3_data(SOR3_ED(k_colours_35306) + sor3_r8(0xFF8808), 0x40u), 0x40u);
}

/* @routine $03575C */
void sor3_lines_3575c(void) {
    for (uint32_t i = 0u; i < 4u * 144u; i += 4u) sor3_w16(0xFF8E02 + i, sor3_r16(0xFF92A0 + i));
}

SOR3_ADDR(k_waves, 0x035840, 0x036B1E, 0x035840);
SOR3_ADDR(k_small_waves, 0x0358C0, 0x036B9E, 0x0358C0);

/* `n` lines of a wave of 64 steps, from a step on. */
static void wave(uint32_t to, uint32_t table, uint32_t step, uint32_t n) {
    const uint8_t *const steps = sor3_data(table, 128u);
    for (uint32_t i = 0u; i < n; i++) sor3_w16(to + 4u * i, sor3_be16(steps + 2u * ((step + i) & 63u)));
}

/* @routine $0357C0
 * How far each line of a plane is moved: three groups that go on by themselves, and two waves. */
void sor3_lines_357c0(void) {
    for (uint32_t i = 0u; i < 24u; i++) {
        const uint32_t line = 0xFF9340 + 4u * i;
        sor3_w32(line, sor3_r32(line) + ((3u - i / 8u) << 12));
    }
    const uint16_t time = sor3_r16(0xFF8852);
    wave(0xFF93A0, SOR3_ED(k_waves), time, 48u);
    wave(0xFF9460, SOR3_ED(k_small_waves), time >> 2, 32u);
}
