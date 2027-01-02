/* The count of the bonus, and the battle mode's cells: texts, digits and numbers. */
#include "sor3_b001.h"
#include "sor3_b002.h"
#include "sor3_b003.h"
#include "sor3_b004.h"
#include "sor3_b005.h"
#include "sor3_b024.h"

SOR3_COLD_CODE

enum { CELLS = 0xC00000 /* the VDP's data */ };

static void cell_out(uint32_t cell) { sor3_dev_write(CELLS, cell & 0xFFFFu, 2u); }

static void earn(uint32_t player, uint32_t points) {
    sor3_w32(player + 0x80u, sor3_r32(player + 0x80u) + points);
    sor3_w8(player + 0x86u, sor3_r8(player + 0x86u) | 1u);
}

/* 100 points from one of the bonuses, with a sound in every second frame. */
static void take(uint32_t player, uint32_t field) {
    sor3_w32(player + field, sor3_r32(player + field) - 100u);
    if ((sor3_r8(0xFFF609) & 1u) == 0u) sor3_sound_queue(0x364u);
    earn(player, 100u);
}

/* @routine $00514A
 * Count a little of a player's bonuses over to his points: first +$40, then +$44, then +$48, which
 * also takes his life bar down, and with two players +$4C when both have no +$48 left. Returns true
 * if nothing was left. The step that is halved returns true also if the life was 0. */
bool sor3_bonus_step_00514a(uint32_t player) {
    if (sor3_r32(player + 0x40u) != 0u) {
        take(player, 0x40u);
        return false;
    }
    if (sor3_r32(player + 0x44u) != 0u) {
        take(player, 0x44u);
        return false;
    }
    const uint32_t left = sor3_r32(player + 0x48u);
    if (left != 0u) {
        if ((sor3_r8(0xFFF609) & 1u) != 0u) return false;
        uint32_t step = sor3_r16(0xFFFB04) > 2u ? 200u : 100u;
        const bool last = left <= 2u * step;
        if (last) step >>= 1;
        sor3_w32(player + 0x48u, left - step);
        sor3_sound_queue(0x364u);
        const uint8_t life = sor3_r8(player + 0x6Cu);
        sor3_w8(player + 0x6Cu, (uint8_t)(life - 1u));
        earn(player, step);
        return last && life == 0u;
    }
    if (sor3_r32(0xFFDF48) + sor3_r32(0xFFE048) != 0u) return false;
    if (sor3_r8(0xFFF516) != 3u || sor3_r32(player + 0x4Cu) == 0u) return true;
    take(player, 0x4Cu);
    return false;
}

/* @routine $0057DE
 * @routine $0072CA
 * A block of cells of a plane that is 64 wide, with numbers that count up. */
void sor3_cells_block_0057de(uint16_t vram, uint16_t cell, uint16_t columns, uint16_t rows) {
    sor3_vram_go(vram);
    for (uint32_t row = 0u; row <= rows; row++) {
        for (uint32_t column = 0u; column <= columns; column++) cell_out(cell++);
        vram = (uint16_t)(vram + 0x80u);
        sor3_vram_go(vram);
    }
}

/* @routine $005D92
 * An object of the battle mode, by its state. */
void sor3_battle_cursor_005d92(uint32_t object) {
    switch (sor3_index(0x005D9Cu, sor3_r16(object), 2u, 6u)) {
    case 0u: sor3_animate(object); break;
    case 4u: sor3_battle_5dc8(object); break;
    case 5u: sor3_battle_5dde(object); break;
    default: sor3_battle_5db8(object); break;
    }
    sor3_animate(object);
}

SOR3_ADDR(k_tiles_007306, 0x0060B6, 0x006F82, 0x0060B6);
SOR3_ADDR(k_tiles_007326, 0x00633C, 0x007208, 0x00633C);

/* @routine $007306
 * Two streams of tiles for the battle mode, to VRAM $6200 and $6700. */
void sor3_battle_tiles_007306(void) {
    sor3_dev_write(SOR3_VDP_CTRL, 0x6200u << 16 | 1u, 4u);
    sor3_nemesis_vdp(SOR3_ED(k_tiles_007306));
    sor3_dev_write(SOR3_VDP_CTRL, 0x6700u << 16 | 1u, 4u);
    sor3_nemesis_vdp(SOR3_ED(k_tiles_007326));
}

/* A half of a text whose letters have two cells by two; the lower half's are one further. */
static void half_text(uint32_t at, uint16_t attributes, uint16_t first) {
    for (;;) {
        const uint16_t letter = sor3_be16(sor3_data(at, 2u));
        at += 2u;
        if ((letter & 0x8000u) != 0u) return;
        const uint16_t left = (uint16_t)((uint16_t)((letter << 2) + first) | attributes);
        cell_out(left);
        cell_out(left + 2u);
    }
}

/* @routine $007332
 * A text in big letters: a word for the bits that all its cells have, then the letters up to a
 * word below 0. */
void sor3_big_text_007332(uint16_t vram, uint32_t text) {
    (void)sor3_vram_at(vram);
    const uint16_t attributes = sor3_be16(sor3_data(text, 2u));
    half_text(text + 2u, attributes, 0x310u);
    (void)sor3_vram_at((uint16_t)(vram + 0x80u));
    half_text(text + 2u, attributes, 0x311u);
}

/* @routine $007382
 * A digit of two cells by two. */
void sor3_big_digit_007382(uint16_t vram, uint16_t digit) {
    const uint32_t cell = 0x8310u + 4u * digit;
    sor3_vram_go(vram);
    cell_out(cell);
    cell_out(cell + 2u);
    sor3_vram_go((uint16_t)(vram + 0x80u));
    cell_out(cell + 1u);
    cell_out(cell + 3u);
}

/* @routine $0073D6
 * A number of two digits, 99 at most. */
void sor3_number_0073d6(uint16_t vram, uint32_t number) {
    sor3_vram_go(vram);
    if (number > 99u) number = 99u;
    cell_out(0x86C0u + number / 10u);
    cell_out(0x86C0u + number % 10u);
}

/* @routine $007458
 * Four rows of 14 cells over what a plane shows; where the list has a 1 that stays. */
void sor3_sign_007458(uint16_t vram, uint32_t cells) {
    sor3_vram_go(vram);
    for (uint32_t row = 0u; row < 4u; row++) {
        for (uint32_t column = 0u; column < 14u; column++) {
            const uint16_t cell = sor3_be16(sor3_data(cells, 2u));
            cells += 2u;
            if (cell != 1u) cell_out(cell + 0x8070u);
            vram = (uint16_t)(vram + 2u);
            sor3_vram_go(vram);
        }
        vram = (uint16_t)(vram + 0x64u);
        sor3_vram_go(vram);
    }
}

SOR3_ADDR(k_colours_007ac4, 0x007B0C, 0x0088C6, 0x007B0C);
SOR3_ADDR(k_colours_007ae8, 0x007B2A, 0x0088E4, 0x007B2A);

/* @routine $007AC0
 * The stage's first colours, others in stage 1, part 1 (from 0); in stage 4, part 3 two scenes set
 * $FFF511. */
void sor3_stage_colours_007ac0(void) {
    sor3_w8(0xFFF50D, 0u);
    (void)sor3_colours(SOR3_ED(k_colours_007ac4));
    const uint32_t place = sor3_r32(0xFFFB02);
    if (place == (3u << 16 | 4u)) {
        const uint8_t scene = sor3_r8(0xFFFB08);
        if (scene == 1u || scene == 4u) sor3_w8(0xFFF511, 1u);
    } else if (place == (1u << 16 | 1u)) {
        sor3_w8(0xFFF50D, 1u);
        (void)sor3_colours(SOR3_ED(k_colours_007ae8));
    }
}
