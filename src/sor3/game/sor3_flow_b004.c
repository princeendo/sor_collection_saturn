/* A level's edge, the sound requests, the line of numbers and bars over the picture, the letters
 * of a level's name and the points at its end. */
#include "sor3_b001.h"
#include "sor3_b004.h"

enum { LEVEL = 0xFFFB04, WIDE = 0xFF8819 };

/* @routine $002F40
 * The slanted edge on the right of stage 5's part 0: whoever stands in the strip of $30 behind it
 * and can be hit is thrown, others and those further out go to `back`. */
sor3_edge_t sor3_level_edge(uint32_t object, uint16_t x, uint16_t y, uint16_t *back) {
    enum { STRIP = 0x30 };
    if (sor3_r32(0xFFFB02) != 5u || sor3_r8(0xFF88E0) != 0u || sor3_r8(0xFF8894) != 1u) return SOR3_EDGE_FREE;
    const uint16_t edge = (uint16_t)(y + 0x420u);
    if (sor3_r16(object) == 0u || edge >= x) return SOR3_EDGE_FREE;
    *back = edge;
    if ((uint16_t)(edge + STRIP) < x || sor3_r16(object + 0x5Cu) != 0u || (sor3_r8(object + 0x58u) & 0x80u) == 0u) {
        return SOR3_EDGE_BACK;
    }
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) | 0x45u);
    sor3_w16(object + 0x36u, 4u);
    sor3_w16(object + 0x60u, (uint16_t)object);
    bool mark = true;
    if ((object & 0xFFFFu) < 0xE700u) {
        mark = sor3_r16(object + 0x0Cu) < 0x0Eu;
        sor3_w16(object + 0x0Eu, (uint16_t)((sor3_r16(object + 0x0Eu) & 1u) | (mark ? 0x1Au : 0x14u)));
    }
    if (mark) sor3_w8(object + 0xCBu, 1u);
    return SOR3_EDGE_THROWN;
}

/* @routine $00326E
 * Ask for a sound in this frame: in the first of eight free places. If others wait already, one
 * from $0400 on is dropped; if all eight are taken, one under $0300 replaces the first that is
 * from $0300 to $03FF, if there is one. */
void sor3_sound_queue(uint32_t request) {
    enum { QUEUE = 0xFFF790, QUEUE_END = QUEUE + 32 };
    const uint32_t number = request & 0xFFFFu;
    for (uint32_t at = QUEUE; at < QUEUE_END; at += 4u) {
        if (sor3_r32(at) == 0u) {
            sor3_w32(at, request);
            return;
        }
        if (number >= 0x400u) return;
    }
    if (number >= 0x300u) return;
    for (uint32_t at = QUEUE; at < QUEUE_END; at += 4u) {
        if (sor3_r8(at + 2u) == 3u) {
            sor3_w32(at, request);
            return;
        }
    }
}

/* The cells of the line. The level part of a bar and its empty part come twice: for a bar, and
 * for the second bar under it. */
enum { ZERO = 0x86C0, NO_DIGIT = 0x86CB, EMPTY = 0x86E9, FULL = 0x86ED, TIMES = 0x86F2, END = 0x86F3, SPACE = 0x86B5, MORE = 0x86B6 };

/* The VDP to a cell of the plane that shows the line: it lies elsewhere in some parts. */
static void line_at(uint16_t cell) {
    (void)sor3_vram_at((uint16_t)(cell + (sor3_r8(WIDE) != 0u ? 0xC000u : 0xE000u)));
}

static void put(uint32_t cell) { sor3_dev_write(SOR3_VDP_DATA, cell & 0xFFFFu, 2u); }

/* `n` cells alike; `n` is a word. */
static void put_cells(uint32_t cell, uint16_t n) {
    for (; n != 0u; n--) put(cell);
}

/* 100,000 to 1, a longword each. */
SOR3_ADDR(k_units, 0x003C64, 0x004B6C, 0x003C64);

enum { MOST = 999990 };

/* @routine $003BE8
 * @routine JP $004AFE
 * Six digits of points at a cell of the map. Zeros in front are blank, but for the USA's and
 * Europe's last one. */
void sor3_points(uint32_t points, uint16_t cell) {
    line_at(cell);
    if (points > MOST) points = MOST;
    const uint8_t *unit = sor3_data(SOR3_ED(k_units), 24u);
    bool begun = false;
    for (uint32_t left = 6u; left-- != 0u; unit += 4) {
        const uint32_t one = sor3_be32(unit);
        uint32_t digit = 0u;
        for (; points >= one; points -= one) digit++;
        begun = begun || digit != 0u;
        const bool shown = begun || (left == 0u && sor3_edition != SOR3_JP);
        put(digit + (shown ? ZERO : NO_DIGIT));
    }
}

/* A bar of four steps a cell, `cells` wide. */
static void bar(uint32_t shown, uint16_t cells, uint32_t second) {
    const uint32_t full = shown >> 2, part = shown & 3u;
    put_cells(FULL + second, (uint16_t)full);
    if (part != 0u) put(EMPTY + second + part);
    put_cells(EMPTY + second, (uint16_t)(cells - full - (part != 0u ? 1u : 0u)));
}

/* @routine $003DA6
 * @routine JP $004CAE
 * A player's bar, which follows the health a step a frame, and the lives. */
void sor3_player_bar(uint32_t player, uint16_t cell) {
    enum { CELLS = 13 };
    if ((sor3_r8(player + 0x6Cu) & 0x80u) != 0u) sor3_w8(player + 0x6Cu, 0u);
    const uint32_t health = sor3_r8(player + 0x6Cu);
    uint32_t shown = sor3_r8(player + 0x6Eu);
    if (shown != health) shown += shown > health ? 0xFFu : 1u;
    shown &= 0xFFu;
    sor3_w8(player + 0x6Eu, (uint8_t)shown);
    line_at(cell);
    bar(shown < 4u * CELLS ? shown : 4u * CELLS, CELLS, 0u);
    uint32_t lives = sor3_r16(player + 0x8Au);
    const bool more = lives > 9u;
    if (more) lives = 9u;
    put(more && sor3_edition != SOR3_JP ? MORE : TIMES);
    put(ZERO + lives);
}

/* @routine $003E62
 * The bar of the enemy or player that `player` (+$5E, or +$60 after it) hit last or holds: what it
 * has left, and after it a sign, or for an enemy with more than one bar their number. It is taken
 * away some time after the last change. */
void sor3_foe_bar(uint32_t player, uint16_t cell) {
    enum { CELLS = 13, WIDTH = 14, LEFT = 0x76, ON = 0x77, TARGET = 0xA2 };
    if (sor3_r16(player) > 0x58u) return;
    uint32_t target;
    if (sor3_r8(0xFF881A) == 4u) {
        target = 0xFFFFF000u;
        sor3_w8(player + LEFT, 2u);
    } else {
        target = sor3_r16_address(player + 0x5Eu);
        if (target == 0u) target = sor3_r16_address(player + 0x60u);
    }

    bool draw = false;
    if (target > 0xFFFFE000u) {
        bool over = sor3_r16(target) == 0u;
        if (!over && sor3_r8(target + 0x1Fu) != 0u) {
            draw = target != sor3_r32(player + TARGET) || sor3_r8(target + 0x6Cu) != sor3_r8(target + 0x6Eu);
            if (!draw) {
                if ((sor3_r8(player + 0x58u) & 0x30u) != 0u) goto stay;
                draw = sor3_r8(player + ON) == 0u;
            }
            if (!draw) {
                sor3_w8(player + LEFT, (uint8_t)(sor3_r8(player + LEFT) - 1u));
                if (sor3_r8(player + LEFT) != 0u) return;
                over = true;
            }
        }
        if (over) {
            sor3_w16(player + 0x5Eu, 0u);
            sor3_w16(player + 0x60u, 0u);
        }
    }
    if (!draw) {
        if ((sor3_r8(player + 0x5Bu) & 1u) != 0u) {
            target = sor3_r16_address(player + 0x70u);
            sor3_w8(target + 0x6Eu, 0u);
        } else {
            if (sor3_r8(player + ON) == 0u) return;
            sor3_w8(player + ON, 0u);
            sor3_w32(player + TARGET, 0u);
            line_at(cell);
            put_cells(SPACE, WIDTH + 1);
            return;
        }
    }

    sor3_w8(player + ON, 0xFFu);
    if ((sor3_r8(target + 0x6Cu) & 0x80u) != 0u) sor3_w8(target + 0x6Cu, 0u);
    const uint32_t health = sor3_r8(target + 0x6Cu), most = sor3_r8(target + 0x6Du);
    uint32_t shown = sor3_r8(target + 0x6Eu);
    if (shown > most) shown = most;
    if (shown > health) shown--;
    else shown = health;
    sor3_w8(target + 0x6Eu, (uint8_t)shown);

    const uint32_t cells = ((most < 4u * CELLS ? most : 4u * CELLS) + 3u) >> 2;
    line_at(cell);
    if (shown > 8u * CELLS) shown = 8u * CELLS;
    const bool foe = target < 0xFFFFE700u;
    bool second = foe && sor3_r16(target + 0x8Au) != 0u;
    if (shown > 4u * CELLS) {
        shown -= 4u * CELLS;
        second = true;
    }
    /* With more health than the maximum the bar is fuller than it is wide, and the count of its
     * empty cells runs through zero: some 65,530 cells, which overwrite all of the video memory,
     * as in the original (us-1p-axel, frame 182,143). Whether the game should stop at the
     * bar's end is Colin's to decide. */
    bar(shown, (uint16_t)cells, second ? 4u : 0u);
    uint16_t spaces = (uint16_t)(WIDTH - cells);
    if (second && foe) {
        put(TIMES);
        put(ZERO + sor3_r16(target + 0x8Au));
        spaces--;
    } else {
        put(END);
    }
    put_cells(SPACE, spaces);
    sor3_w32(player + TARGET, target);
stay:
    sor3_w8(player + LEFT, (sor3_r8(player + 0x5Bu) & 1u) != 0u ? 60u : 180u);
}

/* The points that bring a life, a longword each. */
SOR3_ADDR(k_life_points, 0x0044CC, 0x0053D4, 0x0044CC);

/* @routine $004496
 * @routine JP $005396
 * A life for a player whose points have come so far; in Japan not past nine. */
void sor3_points_life(uint32_t player) {
    if (sor3_r32(player + 0x80u) > MOST) sor3_w32(player + 0x80u, MOST);
    const uint32_t given = sor3_r8(player + 0xF0u);
    if (sor3_be32(sor3_data(SOR3_ED(k_life_points) + 4u * given, 4u)) > sor3_r32(player + 0x80u)) return;
    const uint32_t lives = sor3_r16(player + 0x8Au);
    if (sor3_edition != SOR3_JP || lives < 9u) sor3_w16(player + 0x8Au, (uint16_t)(lives + 1u));
    sor3_w8(player + 0xF0u, (uint8_t)(given + 1u));
    sor3_w8(player + 0x86u, sor3_r8(player + 0x86u) | 1u);
}

/* A quarter of a sine: 128 words, up to $FF. */
SOR3_ADDR(k_wave, 0x004550, 0x005458, 0x004550);

/* @routine $00452A
 * 255 times the sine of an angle of 4,096 to the turn. */
int32_t sor3_wave(uint16_t angle) {
    const uint32_t step = angle >> 3;
    const uint32_t place = ((step & 0x80u) != 0u ? ~step : step) & 0x7Fu;
    const int32_t size = sor3_be16(sor3_data(SOR3_ED(k_wave) + 2u * place, 2u));
    return (step & 0x100u) != 0u ? -size : size;
}

/* @routine $0048A8
 * A letter of a level's name: eight words from the cartridge say where it starts, how it goes and
 * what it shows. Returns the address after them. */
uint32_t sor3_letter_start(uint32_t object, uint32_t from) {
    static const uint8_t to[8] = {0x0E, 0x40, 0x3C, 0x5C, 0x48, 0x64, 0x6C, 0x6A};
    sor3_w16(object + 0x0Cu, 0x130u);
    sor3_w8(object + 0x1Fu, 0u);
    sor3_w8(object + 0x1Eu, (sor3_r8(object + 0x1Eu) & 0x7Bu) | 0x18u);
    sor3_w8(object + 0x58u, sor3_r8(object + 0x58u) & 0x7Fu);
    sor3_w8(object + 0x5Au, sor3_r8(object + 0x5Au) | 0x80u);
    sor3_w16(object + 0x0Au, 0x831Cu);
    sor3_w16(object + 0x10u, 0xFFFFu);
    sor3_w16(object + 0x38u, 0u);
    sor3_w16(object + 0x44u, 0x100u);
    const uint8_t *const words = sor3_data(from, 16u);
    for (uint32_t i = 0u; i < 8u; i++) sor3_w16(object + to[i], sor3_be16(words + 2u * i));
    sor3_w16(object + 0x4Eu, 0x98u);
    sor3_w16(object + 0x4Cu, 0xFF68u);
    return from + 16u;
}

/* @routine $004C04
 * A letter goes back the way that it came. */
void sor3_letter_leave(uint32_t object) {
    sor3_w16(object + 0x64u, (uint16_t)(0u - sor3_r16(object + 0x64u)));
    sor3_w16(object, 0x0Au);
}

/* @routine $004D96
 * The letter is done when none of the name moves any more. */
void sor3_letter_end(uint32_t object) {
    if (sor3_r16(0xFFF72A) != 0u) return;
    sor3_w16(object, 0u);
    sor3_w16(object + 0x0Cu, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w8(object + 0x58u, 0u);
    sor3_w8(object + 0x1Eu, 0u);
    sor3_w8(0xFFF517, 0xFFu);
    sor3_w16(0xFFF662, 0x0Au);
}

/* @routine $005116
 * What is left of the three bonuses at a level's end goes to the points at once. */
void sor3_bonus_add(uint32_t player) {
    for (uint32_t at = player + 0x40u; at < player + 0x4Cu; at += 4u) {
        sor3_w32(player + 0x80u, sor3_r32(player + 0x80u) + sor3_r32(at));
        sor3_w32(at, 0u);
    }
    sor3_w8(player + 0x6Cu, 0u);
    sor3_w8(player + 0x6Eu, 0u);
    sor3_w8(player + 0x86u, sor3_r8(player + 0x86u) | 1u);
}

/* The points for each level, and for each level and what is at $FFFF08 (words, five a level). */
SOR3_ADDR(k_bonus_level, 0x0052B8, 0x00618E, 0x0052B8);
SOR3_ADDR(k_bonus_time, 0x00533C, 0x006212, 0x00533C);

/* @routine $0052AA
 * The bonus for the level. */
void sor3_bonus_level(uint32_t player) {
    const uint32_t at = (uint32_t)(int32_t)(int16_t)(uint16_t)(sor3_r16(LEVEL) << 2);
    sor3_w32(player + 0x40u, sor3_be32(sor3_data(SOR3_ED(k_bonus_level) + at, 4u)));
}

/* @routine $0052D8
 * The bonus for the health: 50 points a step, and 100 for those over four; from level 3 on twice
 * as much. */
void sor3_bonus_health(uint32_t player) {
    const uint32_t health = sor3_r8(player + 0x6Cu);
    const uint32_t points = health > 4u ? 200u + 100u * (health - 4u) : 50u * health;
    sor3_w32(player + 0x48u, sor3_r16(LEVEL) > 2u ? 2u * points : points);
}

/* @routine $005326
 * The bonus by the level and the word at $FFFF08. The high word is the product's, 0 in a game. */
void sor3_bonus_time(uint32_t player) {
    const uint32_t row = 10u * sor3_r16(LEVEL);
    const uint32_t at = (uint32_t)(int32_t)(int16_t)(uint16_t)(row + sor3_r16(0xFFFF08));
    sor3_w32(player + 0x44u, (row & 0xFFFF0000u) | sor3_be16(sor3_data(SOR3_ED(k_bonus_time) + at, 2u)));
}
