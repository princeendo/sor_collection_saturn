/* States and effects of the bosses whose frame is $013F86. +$0E is an object's frame (bit 0:
 * looks right), +$3C its height, +$48 to +$54 speeds, +$CE a step, +$D0 a time. */
#include "sor3_b009.h"

/* @routine $015320
 * Go on, faster to the side by +$C8 each frame, for a time; then keep the speeds and stop. */
void sor3_foe_swing_15320(uint32_t object) {
    sor3_w32(object + 0x54u, sor3_r32(object + 0x4Cu));
    const uint32_t speed = sor3_r32(object + 0x48u) + sor3_r32(object + 0xC8u);
    sor3_w32(object + 0x50u, speed);
    sor3_w32(object + 0x48u, speed);
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD0u, 0u);
    sor3_w32(object + 0x94u, speed);
    sor3_w32(object + 0xA6u, sor3_r32(object + 0x4Cu));
    sor3_w32(object + 0xAAu, sor3_r32(object + 0xC8u));
    sor3_w32(object + 0x48u, 0u);
    sor3_w32(object + 0x4Cu, 0u);
    sor3_w32(object + 0xC8u, 0u);
    sor3_w16(object, 0x36u);
}

/* @routine $015508 */
void sor3_foe_15508(uint32_t object) {
    if (sor3_r8(object + 0xBBu) != 3u) return;
    sor3_w16(object + 0xD0u, 0x10u);
    sor3_w16(object, 0x74u);
}

/* @routine $015792 */
void sor3_foe_15792(uint32_t object) {
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD4u, 0u);
    sor3_w16(object, 0x6Eu);
    sor3_w8(0xFFF880, 1u);
}

/* @routine $015D94 */
void sor3_foe_15d94(uint32_t object) {
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    const uint16_t left = (uint16_t)(sor3_r16(object + 0xD0u) - 1u);
    sor3_w16(object + 0xD0u, left);
    if ((left & 0x8000u) == 0u) return;
    sor3_w16(object + 0xD0u, 0u);
    sor3_w16(object, 0x58u);
}

/* @routine $015DF4
 * Three of them in the first three slots: when two are ready ($FFF801), the first changes
 * places with the third, and all three go on, each after a time of its own. */
void sor3_foe_swap_15df4(uint32_t object) {
    enum { READY = 0xFFF801 };
    if (sor3_r8(READY) < 2u || (object & 0xFFFFu) != 0xE100u) {
        if (sor3_r8(object + 0xCCu) == 2u) sor3_w8(READY, (uint8_t)(sor3_r8(READY) + 1u));
        return;
    }
    const uint32_t second = object + 0x100u, third = object + 0x200u;
    const uint32_t x = sor3_r32(object + 0x40u), y = sor3_r32(object + 0x44u);
    sor3_w32(object + 0x40u, sor3_r32(third + 0x40u));
    sor3_w32(object + 0x44u, sor3_r32(third + 0x44u));
    sor3_w32(third + 0x40u, x);
    sor3_w32(third + 0x44u, y);
    sor3_w16(object + 0xD0u, 0x70u);
    sor3_w16(second + 0xD0u, 0x41u);
    sor3_w16(third + 0xD0u, 9u);
    sor3_w16(object, 0x5Au);
    sor3_w16(second, 0x5Au);
    sor3_w16(third, 0x5Au);
}

/* @routine $016026
 * Whether a player who was hit (states $06, $0A) lies: no more springing up (+$6F bit 2), and
 * no speed up or down. */
bool sor3_player_down_16026(uint32_t player) {
    const uint16_t state = sor3_r16(player);
    if (state != 6u && state != 0x0Au) return false;
    return (sor3_r8(player + 0x6Fu) & 4u) == 0u && sor3_r16(player + 0x4Cu) == 0u;
}

/* A boss's next frame and his next state, by +$CD. */
SOR3_ADDR(k_next_frames, 0x01626A, 0x0170BC, 0x01626A);
SOR3_ADDR(k_next_states, 0x016270, 0x0170C2, 0x016270);

/* @routine $01623C */
void sor3_foe_next_1623c(uint32_t object) {
    sor3_w8(0xFFF520, 0u);
    const uint32_t next = 2u * sor3_r8(object + 0xCDu);
    const uint16_t frame = sor3_be16(sor3_data(SOR3_ED(k_next_frames) + next, 2u));
    sor3_w16(object + 0x0Eu, (sor3_r16(object + 0x0Eu) & 1u) | frame);
    sor3_w16(object, sor3_be16(sor3_data(SOR3_ED(k_next_states) + next, 2u)));
    sor3_w16(object + 0xCEu, 0u);
    sor3_w8(object + 0xDEu, sor3_r8(object + 0xDEu) | 1u);
}

/* For each of a picture's rows of tiles the distance to the list of its tiles, which ends with a
 * negative number. */
SOR3_ADDR(k_rows, 0x01634A, 0x01719C, 0x01634A);

/* @routine $01631E
 * Change a picture's row `y` of pixels: in each of its tiles a longword, of which `keep` stays
 * and to which `set` is added. */
void sor3_tiles_row_1631e(uint32_t tiles, uint16_t y, uint32_t keep, uint32_t set) {
    const uint32_t row = 4u * (y & 7u);
    uint32_t list = SOR3_ED(k_rows) + 2u * (uint32_t)(y >> 3);
    list = SOR3_ED(k_rows) + (uint32_t)(int16_t)sor3_be16(sor3_data(list, 2u));
    for (;; list += 2u) {
        const uint16_t tile = sor3_be16(sor3_data(list, 2u));
        if ((tile & 0x8000u) != 0u) return;
        const uint32_t at = tiles + (uint32_t)(int16_t)(uint16_t)(32u * tile + row);
        sor3_w32(at, (sor3_r32(at) & keep) | set);
    }
}

/* A frame up or down. True: on the ground again, and still. */
static bool fall(uint32_t object) {
    const uint32_t speed = sor3_r32(object + 0x4Cu);
    const uint32_t height = sor3_r32(object + 0x3Cu) + speed;
    const bool ground = (height & 0x80000000u) == 0u;
    sor3_w32(object + 0x3Cu, ground ? 0u : height);
    sor3_w32(object + 0x4Cu, ground ? 0u : speed + 0x4000u);
    if (ground) sor3_w32(object + 0x48u, 0u);
    return ground;
}

/* @routine $0165A6 */
bool sor3_foe_fall_165a6(uint32_t object) {
    const uint32_t aside = sor3_r32(object + 0x48u);
    sor3_w32(object + 0x50u, aside);
    sor3_w32(object + 0x54u, sor3_r32(object + 0xBCu));
    sor3_w32(object + 0xAEu, aside);
    if (!fall(object)) return false;
    sor3_w32(object + 0xAEu, 0u);
    sor3_w32(object + 0xBCu, 0u);
    return true;
}

/* @routine $0165EA */
bool sor3_foe_fall_165ea(uint32_t object) {
    sor3_w32(object + 0x50u, sor3_r32(object + 0x48u));
    return fall(object);
}

/* @routine $01665C
 * Start a jump with two speeds of the cartridge, to the side that he looks to and up. */
void sor3_foe_jump_1665c(uint32_t object, uint32_t speeds) {
    const uint8_t *const speed = sor3_data(speeds, 8u);
    const uint32_t aside = sor3_be32(speed);
    sor3_w16(object + 0xCEu, 0u);
    sor3_w32(object + 0x3Cu, 0u);
    sor3_w32(object + 0x48u, (sor3_r8(object + 0x0Fu) & 1u) != 0u ? 0u - aside : aside);
    sor3_w32(object + 0x4Cu, sor3_be32(speed + 4));
}

/* Speeds to the side and into the depth, by the way that +$D2 says. */
SOR3_ADDR(k_ways, 0x016776, 0x0175C8, 0x016776);

/* @routine $016762 */
void sor3_foe_aim_16762(uint32_t object) {
    const uint32_t way = (uint32_t)(int16_t)(uint16_t)(8u * sor3_r16(object + 0xD2u));
    const uint8_t *const speed = sor3_data(SOR3_ED(k_ways) + way, 8u);
    sor3_w32(object + 0x48u, sor3_be32(speed));
    sor3_w32(object + 0xBCu, sor3_be32(speed + 4));
}

/* A palette line to work RAM. */
static void line(uint32_t to, uint32_t from) {
    const uint8_t *const colours = sor3_data(from, 32u);
    for (uint32_t i = 0u; i < 32u; i += 4u) sor3_w32(to + i, sor3_be32(colours + i));
}

/* Three palette lines, each for two frames. */
SOR3_ADDR(k_flicker, 0x016A3A, 0x01788C, 0x016A3A);

/* @routine $016A04 */
void sor3_foe_colours_16a04(uint32_t object) {
    const uint8_t step = sor3_r8(object + 0xB9u);
    line(0xFFFA20, SOR3_ED(k_flicker) + 16u * (step & 0xFEu));
    sor3_w8(0xFFF500, 1u);
    sor3_w8(object + 0xB9u, step == 5u ? 0u : (uint8_t)(step + 1u));
}

/* @routine $016A9A
 * Nothing. The original looks for a thing of kind $40 in 13 places, and sets a bit (+$1E bit 1)
 * only where it finds that it is set. */
void sor3_foe_16a9a(uint32_t object) { (void)object; }

/* The boss's tiles in work RAM. The pictures that the next two take apart and put together are
 * three pairs of 4 x 4 tiles, one below the other in a column, and two single rows of them. */
enum { TILES = 0xFF5800, STEPS = 0xFFACFE, TILE = 32, COLUMN = 4 * 32 };

/* The place of the words (4 pixels) `n` words to the right of a tile's left half; `next` is the
 * distance to the tile on its right. */
static uint32_t half(uint32_t tile, int32_t n, uint32_t next) {
    return tile + (uint32_t)(n >> 1) * next + 2u * ((uint32_t)n & 1u);
}

/* Move the left (right) three tiles of a row by 4 pixels out to the right (left), and blank what
 * gets free. */
static void move(uint32_t tile, uint32_t next, bool right) {
    for (int32_t i = 0; i < 5; i++) {
        const uint32_t from = half(tile, right ? -i : i + 1, next);
        const uint32_t to = half(tile, right ? 1 - i : i, next);
        for (uint32_t row = 0u; row < TILE; row += 4u) sor3_w16(to + row, sor3_r16(from + row));
    }
    const uint32_t blank = half(tile, right ? -4 : 5, next);
    for (uint32_t row = 0u; row < TILE; row += 4u) sor3_w16(blank + row, 0u);
}

/* The uppermost tiles of the picture's left half and right half, up to a 0. */
SOR3_ADDR(k_left_tiles, 0x016BF0, 0x017A42, 0x016BF0);
SOR3_ADDR(k_right_tiles, 0x016BF6, 0x017A48, 0x016BF6);

static void move_all(uint32_t list, uint32_t single, bool right) {
    for (;; list++) {
        const uint32_t first = *sor3_data(list, 1u);
        if (first == 0u) return;
        const uint32_t tiles = first == single ? 1u : 4u;
        for (uint32_t i = 0u; i < tiles; i++) {
            move(TILES + TILE * (first + i), first == single ? TILE : COLUMN, right);
        }
    }
}

/* @routine $016AC0
 * Take the picture apart: each half goes out by 4 pixels, six times. */
bool sor3_tiles_apart_16ac0(uint32_t object) {
    const uint16_t step = sor3_r16(STEPS);
    if (step == 6u) return true;
    sor3_w16(STEPS, (uint16_t)(step + 1u));
    sor3_w8(object + 0x1Eu, sor3_r8(object + 0x1Eu) | 0x20u);
    move_all(SOR3_ED(k_left_tiles), 0x26u, true);
    move_all(SOR3_ED(k_right_tiles), 0x4Bu, false);
    return false;
}

/* The whole picture in the cartridge, and the tiles of each step: four rows of them. For the left
 * half it is the place that changes with the step, for the right half what is taken. */
SOR3_ADDR_ALL(k_whole, 0x15A5A6);
SOR3_ADDR(k_left_places, 0x016D68, 0x017BBA, 0x016D68);
SOR3_ADDR(k_left_from, 0x016D80, 0x017BD2, 0x016D80);
SOR3_ADDR(k_right_from, 0x016D84, 0x017BD6, 0x016D84);
SOR3_ADDR(k_right_places, 0x016D9C, 0x017BEE, 0x016D9C);

/* Show a half's first `halves` half tiles. Of an odd number the first lies in, or comes from, a
 * tile's right half (`to_odd`, `from_odd`). Places before `columns` are in columns of 4. */
static void show(uint32_t places, uint32_t from_tiles, uint32_t columns, int32_t halves, int32_t to_odd,
                 int32_t from_odd) {
    for (uint32_t i = 0u; i < 4u; i++) {
        const uint32_t place = *sor3_data(places + i, 1u);
        const uint32_t tile = *sor3_data(from_tiles + i, 1u);
        const uint32_t tiles = place < columns ? 4u : 1u;
        const uint32_t next = place < columns ? COLUMN : TILE;
        for (uint32_t n = 0u; n < tiles; n++) {
            for (int32_t k = 0; k < halves; k++) {
                const uint32_t to = half(TILES + TILE * (place + n), to_odd + k, next);
                const uint8_t *const from =
                    sor3_data(half(k_whole + TILE * (tile + n), from_odd + k, next), 30u);
                for (uint32_t row = 0u; row < TILE; row += 4u) {
                    sor3_w16(to + row, sor3_be16(from + row));
                }
            }
        }
    }
}

/* @routine $016BFC
 * Put the picture together again: both halves come in from outside, 4 pixels more each time. */
bool sor3_tiles_together_16bfc(void) {
    const uint16_t step = sor3_r16(STEPS);
    if (step == 6u) return true;
    const uint32_t lists = (uint32_t)(int16_t)(uint16_t)(4u * step);
    const int32_t halves = step + 1, odd = (step & 1) ^ 1;
    show(SOR3_ED(k_left_places) + lists, SOR3_ED(k_left_from), 0x24u, halves, odd, 0);
    sor3_w16(STEPS, (uint16_t)(step + 1u));
    show(SOR3_ED(k_right_places), SOR3_ED(k_right_from) + lists, 0x4Bu, halves, 0, odd);
    return false;
}

SOR3_ADDR(k_colours, 0x016DB2, 0x017C04, 0x016DB2);

/* @routine $016DA0 */
void sor3_foe_palette_16da0(void) { line(0xFFFAA0, SOR3_ED(k_colours)); }

/* @routine $0170CA
 * Set each pixel (4 bits) to $F that is not 0 in a picture of the cartridge. */
uint32_t sor3_tiles_mask_170ca(uint32_t to, uint32_t from, uint16_t less_one) {
    const uint32_t size = 4u * (less_one + 1u);
    for (uint32_t done = 0u; done < size;) {
        const uint32_t n = size - done < 2048u ? size - done : 2048u;
        const uint8_t *const pixels = sor3_data(from + done, n);
        for (uint32_t i = 0u; i < n; i++) {
            uint8_t set = (pixels[i] & 0x0Fu) != 0u ? 0x0Fu : 0u;
            if ((pixels[i] & 0xF0u) != 0u) set |= 0xF0u;
            if (set != 0u) sor3_w8(to + done + i, sor3_r8(to + done + i) | set);
        }
        done += n;
    }
    return size;
}
