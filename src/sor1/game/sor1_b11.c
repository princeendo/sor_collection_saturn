/* Batch 11: a player led to a place, objects coming into view, the panel, the
 * demonstration, a plane's strips and the eleven sprites that slide in and out. */
#include "sor1_game.h"

/* @routine $0050A6
 * While $FFFA56 is set, lead a player who stands on the ground: in place of its pad, press
 * the direction to depth $28-$2B and X below $23C, then (bit 5 of +$4B) to depth $50-$53
 * and X $CB-$D6 for player 1, $159-$164 for player 2. The first to get to the first
 * place makes an object of type $46. When all in the game are at the second (bit 6),
 * $FFFA56 ends and $FFDE00 and $FFFA79 are set. */
void sor1_player_lead(uint32_t player) {
    enum { UP = 0x0101, DOWN = 0x0202, LEFT = 0x0404, RIGHT = 0x0808, B = 0x1010 };
    if (sor1_r8(0xFFFA56u) == 0u) return;
    const bool first = (player & 0xFFFFu) == 0xB800u;
    sor1_w16(player + 0x7Cu, 0u);
    if (sor1_r16(player + 0x4Cu) != 0u) {
        sor1_w16(player + 0x4Cu, 0u);
        sor1_w8(player + 0x30u, 3u);
    }
    if (sor1_r32(player + 0x24u) != 0u) return;
    const uint16_t x = sor1_r16(player + 0x10u), depth = sor1_r16(player + 0x14u);
    uint8_t reached = sor1_r8(player + 0x4Bu);
    const uint16_t near = (reached & 0x20u) == 0u ? 0x28u : 0x50u;
    uint16_t press = depth < near ? DOWN : depth >= near + 4u ? UP : 0u;
    if (press == 0u && (reached & 0x20u) == 0u) {
        if (x >= 0x23Cu) {
            press = LEFT;
        } else {
            reached |= 0x20u;
            sor1_w8(player + 0x4Bu, reached);
            const uint8_t made = sor1_r8(0xFFFA57u);
            sor1_w8(0xFFFA57u, made | 1u);
            if ((made & 1u) == 0u) {
                uint32_t object;
                (void)sor1_free_d100(&object); /* with none free, the original writes past the last */
                sor1_w8(object, 0x46u);
                sor1_w16(object + 0x10u, 0x0210u);
                sor1_w16(object + 0x14u, 0x0010u);
                sor1_w16(object + 0x18u, 0x00A0u);
                sor1_w8(player + 0x30u, sor1_r8(player + 0x30u) | 1u);
                press = B;
            } else {
                press = DOWN; /* on to the second place */
            }
        }
    } else if (press == 0u && (reached & 0x40u) == 0u) {
        const uint16_t to = first ? 0x00D6u : 0x0164u;
        if (x > to) {
            press = LEFT;
        } else if (x <= to - 12u) {
            press = RIGHT;
        } else {
            const uint8_t there = (uint8_t)(sor1_r8(0xFFFA76u) + 1u);
            sor1_w8(0xFFFA76u, there);
            if (there > (sor1_r8(0xFFFF18u) == 3u ? 1u : 0u)) {
                sor1_w8(0xFFFA56u, 0u);
                sor1_w8(0xFFDE00u, 1u);
                sor1_w8(0xFFFA79u, 1u);
            }
            sor1_w8(player + 0x4Bu, reached | 0x40u);
            if (first) press = RIGHT;
        }
    }
    const uint32_t pad = first ? 0xFFFC04u : 0xFFFC08u;
    sor1_w16(player + 0x54u, (sor1_r16(player + 0x54u) & 0x8080u) | press);
    sor1_w16(pad, (sor1_r16(pad) & 0x8080u) | press);
}

/* @routine $00A59C
 * Place an object on the screen, hidden (bit 0 of +1), and show it when it comes into
 * view: near the screen, or, with bit 7 of +$40, once the camera's X has got to its own.
 * In stage 8, near the screen with bit 7, else once its X is over $144 to the right of the
 * camera's. True when shown; bit 7 of +$40 then ends. */
bool sor1_appear(uint32_t object) {
    sor1_w8(object + 1u, sor1_r8(object + 1u) | 1u);
    sor1_screen_place(object);
    const bool waits = (sor1_r8(object + 0x40u) & 0x80u) != 0u, last = sor1_r16(0xFFFF02u) == 7u;
    const uint16_t camera = sor1_r16(0xFFE002u), x = sor1_r16(object + 0x10u);
    bool shown;
    if (waits == last) {
        shown = sor1_near_screen(object);
    } else if (last) {
        shown = (int16_t)(uint16_t)(camera + 0x144u) < (int16_t)x;
    } else {
        shown = camera >= x;
    }
    if (!shown) return false;
    sor1_w8(object + 1u, sor1_r8(object + 1u) & 0xFEu);
    sor1_w8(object + 0x40u, sor1_r8(object + 0x40u) & 0x7Fu);
    return true;
}

/* @routine $00AD2A
 * The kind of ground at an object's own place, and its height. */
uint8_t sor1_ground_here(uint32_t object, uint16_t *height) { return sor1_ground(object, 0u, 0u, 0u, height); }

/* @routine $010484
 * Copy 32 bytes. The caller reads nothing back. */
void sor1_copy32(uint32_t from, uint32_t to) {
    sor1_copy16(from, to);
    sor1_copy16(from + 16u, to + 16u);
}

/* @routine $010CCC
 * The BCD byte at `number` as two tall digits in the panel's map. */
void sor1_panel_number(uint32_t number) {
    const uint8_t digits = sor1_r8(number);
    sor1_digit_cells(0xFF602Eu, digits >> 4, 0x06C0u);
    sor1_digit_cells(0xFF6030u, digits & 0x0Fu, 0x06C0u);
}

/* @routine $010F32
 * For each of the `last` + 1 bytes at `list`, a row of four in the table at $06EE52,
 * send the first `last_tile` + 1 tiles it names, out of those at `tiles`. */
void sor1_tile_rows_send(uint32_t list, uint32_t tiles, uint16_t last, uint16_t last_tile) {
    for (uint32_t i = 0; i <= last; i++) {
        const uint8_t *names = sor1_data(0x06EE52u + sor1_data(list + i, 1u)[0] * 4u, last_tile + 1u);
        for (uint32_t j = 0; j <= last_tile; j++) (void)sor1_tile_send(tiles + names[j] * 32u);
    }
}

/* @routine $0119AC
 * In a demonstration ($FFFF2A): send the tiles listed at $011A20, make an object of type
 * $3E, and set both players' characters, three lives each and the time ($FFFB52). */
void sor1_demo_start(void) {
    if (sor1_r8(0xFFFF2Au) == 0u) return;
    sor1_kosinski(0x0389A0u, 0xFF7000u);
    sor1_dev_write(0xC00004u, 0x54000003u, 4u);
    for (uint32_t list = 0x011A20u;; list++) {
        const uint8_t tile = sor1_data(list, 1u)[0];
        if (tile == 0xFFu) break;
        (void)sor1_tile_send(0xFF7000u + tile * 32u);
    }
    sor1_w8(0xFFD100u, 0x3Eu);
    sor1_w8(0xFFFF1Eu, 0u);
    sor1_w8(0xFFFF1Fu, 2u);
    sor1_w8(0xFFFF20u, 3u);
    sor1_w8(0xFFFF23u, 3u);
    sor1_w16(0xFFFB52u, 900u);
    sor1_w8(0xFFFF18u, sor1_r8(0xFFFF18u) | 3u);
}

static uint16_t next_word(uint32_t *at) {
    const uint16_t w = sor1_be16(sor1_data(*at, 2u));
    *at += 2u;
    return w;
}

/* Square `number` of those unpacked at $FF8000, 256 bytes each. The original's offset is
 * a signed word. */
static uint32_t blocks_at(uint16_t number) { return 0xFF8000u + (uint32_t)(int32_t)(int16_t)(uint16_t)(number << 8); }

/* @routine $0199C6
 * A plane's strips and their block map at `to`, from entry `offset` of the table at
 * $05F788: a packed set of block squares, 16 by 16, then +$44, and for each strip its
 * rows less one (+$46), +$4C and +$48; +$4A is the plane's width less one. The squares
 * are named next, up to a negative word, then how far on the next strip's map is. A map
 * row is $150 blocks ($140 in stage 8). A plane whose +$42 is 2 has only 6 rows of 5
 * squares, $50 blocks a row, named row by row. */
void sor1_strips_map(uint32_t plane, uint16_t offset, uint32_t to) {
    uint32_t list = 0x05F788u + (uint32_t)(int16_t)sor1_be16(sor1_data(0x05F788u + (uint32_t)(int16_t)offset, 2u));
    sor1_kosinski(sor1_be32(sor1_data(list, 4u)), 0xFF8000u);
    list += 4u;
    sor1_w16(plane + 0x44u, next_word(&list));
    const uint32_t width = sor1_r16(0xFFFF02u) == 7u ? 0x140u : 0x150u;
    for (uint32_t strip = plane + 0x46u;; strip += 0x12u) {
        const uint16_t last_row = next_word(&list);
        if ((last_row & 0x8000u) != 0u) return;
        sor1_w16(strip, last_row);
        sor1_w16(strip + 4u, (uint16_t)(sor1_r16(plane + 0x2Eu) - 1u));
        sor1_w32(strip + 6u, sor1_be32(sor1_data(list, 4u)));
        list += 4u;
        sor1_w16(strip + 2u, next_word(&list));
        if (sor1_r16(plane + 0x42u) == 2u) {
            for (uint32_t y = 0; y < 6u; y++) {
                for (uint32_t x = 0; x < 5u; x++) {
                    const uint32_t from = blocks_at(next_word(&list)), at = to + y * 0x500u + x * 16u;
                    for (uint32_t row = 0; row < 16u; row++) sor1_copy16(from + row * 16u, at + row * 0x50u);
                }
            }
            return;
        }
        for (uint32_t at = to;; at += 16u) {
            const uint16_t number = next_word(&list);
            if ((number & 0x8000u) != 0u) break;
            const uint32_t from = blocks_at(number);
            for (uint32_t row = 0; row <= last_row; row++) sor1_copy16(from + row * 16u, at + row * width);
        }
        to += (uint32_t)(int16_t)next_word(&list);
    }
}

/* Move the sprites at $FFDA10: five across by `step`, one down, five across the other
 * way. Returns the X of the last. */
static uint16_t slide(uint16_t step) {
    for (uint32_t at = 0xFFDA16u; at < 0xFFDA3Eu; at += 8u) sor1_w16(at, (uint16_t)(sor1_r16(at) + step));
    sor1_w16(0xFFDA38u, (uint16_t)(sor1_r16(0xFFDA38u) + step));
    for (uint32_t at = 0xFFDA46u; at < 0xFFDA6Eu; at += 8u) sor1_w16(at, (uint16_t)(sor1_r16(at) - step));
    return sor1_r16(0xFFDA66u);
}

/* @routine $01077C
 * The opening of a stage, by steps ($FFFB48): fade the first 17 colours in, slide eleven
 * sprites in, start the music, hold ($FFFB4A), slide them out, hold, then mode $14 with a
 * fade of $40. */
void sor1_opening(void) {
    const uint16_t step = sor1_r16(0xFFFB48u);
    switch (step) {
    case 0u:
        if (sor1_fade_in(16u) != 0u) return;
        break;
    case 2u:
        if (slide(4u) >= 0x178u) return;
        sor1_w16(0xFFFB4Au, 0x60u);
        sor1_stage_music();
        break;
    case 6u:
        if (slide(0xFFFAu) < 0x200u) return;
        sor1_w16(0xFFFB4Au, 0x30u);
        break;
    case 4u:
    case 8u:
        sor1_w16(0xFFFB4Au, (uint16_t)(sor1_r16(0xFFFB4Au) - 1u));
        if (sor1_r16(0xFFFB4Au) != 0u) return;
        break;
    default: /* 10, the last */
        sor1_w16(0xFFFB0Cu, 0x40u);
        sor1_w16(0xFFFF00u, 0x14u);
        return;
    }
    sor1_w16(0xFFFB48u, (uint16_t)(step + 2u));
}

/* @routine $002ADC
 * A jump to $00389A, for the players' states. */
void sor1_state_gravity(uint32_t player) { sor1_gravity(player); }
