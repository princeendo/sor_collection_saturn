/* Batch 15: scores and lines of text, object helpers of stages 2 and 3, and the lines of
 * a plane that scrolls in bands. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $0166D4
 * An enemy's cry as it is beaten, type $58's or the others'. With bit 6 of $FFFA05 it
 * also sets $FFFA79, unless the object at +$5E (when +$5D says there is one) has
 * strength (+$32) left. */
void sor1_beaten_cry(uint32_t object) {
    const uint8_t cry = sor1_r8(object) == 0x58u ? 0xD5u : 0xDAu;
    if ((sor1_r8(0xFFFA05u) & 0x40u) != 0u &&
        (sor1_r8(object + 0x5Du) == 0u || (int16_t)sor1_r16(sor1_r16(object + 0x5Eu) + 0x32u) <= 0)) {
        sor1_w8(0xFFFA79u, 1u);
    }
    sor1_sound_queue(cry);
}

/* @routine $017F9C
 * Clear the +$5D, +$5E and +$40 of the object at +$5E (when +$5D says there is one), if
 * it is one of the 32 from $FFB900. */
void sor1_link_clear(uint32_t object) {
    if (sor1_r8(object + 0x5Du) == 0u) return;
    const uint32_t other = sor1_r16(object + 0x5Eu);
    if (other < 0xB900u || other >= 0xC900u) return;
    sor1_w8(other + 0x5Du, 0u);
    sor1_w16(other + 0x5Eu, 0u);
    sor1_w8(other + 0x40u, 0u);
}

/* @routine $018ABC
 * @inside $018AC8
 * Send the six digits of a player's score ($FFFF09, player 2's $FFFF11) to the VDP. */
void sor1_score_send(bool second) {
    const uint32_t score = second ? 0xFFFF11u : 0xFFFF09u;
    sor1_dev_write(VDP_CTRL, second ? 0x50BE0003u : 0x508A0003u, 4u);
    for (uint32_t i = 0; i < 3u; i++) sor1_digits_send(sor1_r8(score + i), 0x07DBu);
}

/* @routine $018516
 * The two digits of a decimal (BCD) byte as cells at `to`. */
void sor1_digits_cells(uint8_t digits, uint32_t to, uint16_t add) {
    sor1_w16(to, (uint16_t)((digits >> 4) + add));
    sor1_w16(to + 2u, (uint16_t)((digits & 0x0Fu) + add));
}

/* @routine $018532
 * Queue a line of text at $FF8000, for $FFFA4F: the VDP command and the characters of
 * `text`, up to $FF, in `palette` ($2000 here; $01852C has $4000). Returns the end of
 * its cells (A4), where callers put digits. Moves $FFFB4C on by 2. */
uint32_t sor1_line_queue(uint32_t text, uint16_t palette) {
    uint32_t to = 0xFF8008u;
    sor1_w32(0xFF8000u, sor1_be32(sor1_data(text, 4u)));
    sor1_w32(0xFF8004u, 0x00160000u);
    for (text += 4u;; text++, to += 2u) {
        const uint8_t character = sor1_data(text, 1u)[0];
        if (character == 0xFFu) break;
        sor1_w16(to, (uint16_t)(character + 0x07C0u + palette));
    }
    sor1_w8(0xFFFA4Fu, 1u);
    sor1_w16(0xFFFB4Cu, (uint16_t)(sor1_r16(0xFFFB4Cu) + 2u));
    return to;
}

/* @routine $01881C
 * The sound of a bonus being counted. */
void sor1_bonus_sound(void) { sor1_sound_queue(0xBCu); }

/* @routine $0188A8
 * The two digits of a decimal (BCD) byte as cells to the VDP. */
void sor1_digits_send(uint8_t digits, uint16_t add) {
    sor1_dev_write(VDP_DATA, (uint16_t)((digits >> 4) + add), 2u);
    sor1_dev_write(VDP_DATA, (uint16_t)((digits & 0x0Fu) + add), 2u);
}

/* @routine $0189A4
 * Add the three decimal (BCD) bytes before `from_end` to those before `end`; over
 * 999999 the sum becomes 999900. */
void sor1_score_add(uint32_t end, uint32_t from_end) {
    uint32_t carry = 0u;
    for (uint32_t i = 1u; i <= 3u; i++) {
        const uint32_t a = sor1_r8(end - i), b = sor1_r8(from_end - i);
        uint32_t sum = a + b + carry;
        if ((a & 0x0Fu) + (b & 0x0Fu) + carry > 9u) sum += 6u;
        carry = sum > 0x9Fu ? 1u : 0u;
        sor1_w8(end - i, (uint8_t)(sum + carry * 0x60u));
    }
    if (carry != 0u) sor1_w32(end - 4u, 0x00999900u);
}

/* @routine $018A52
 * Send `last` + 1 lines of 23 cells named by a list of pointers, each to a VDP command
 * and the cells. Returns the rest of the list (A4): $018A3A goes on with it. */
uint32_t sor1_lines_send(uint32_t list, uint32_t last) {
    for (uint32_t i = 0; i <= last; i++, list += 4u) {
        const uint32_t line = sor1_be32(sor1_data(list, 4u));
        sor1_byte_map_add(line + 4u, sor1_be32(sor1_data(line, 4u)), 22u, 0u, 0x27C0u);
    }
    return list;
}

/* @routine $007E92
 * The first free object of the 48 from $FFD080 down; false when there is none. */
bool sor1_free_d080(uint32_t *object) {
    for (*object = 0xFFD080u; *object >= 0xFFB900u; *object -= 0x80u) {
        if (sor1_r8(*object) == 0u) return true;
    }
    return false;
}

/* @routine $00AD24
 * The ground `dy` from an object's height: sor1_ground() with no step aside. */
uint8_t sor1_ground_under(uint32_t object, uint16_t dy, uint16_t *height) {
    return sor1_ground(object, 0u, 0u, dy, height);
}

/* @routine $00F544
 * Make an object of type $28 for this one (its +$42), when one is free. */
void sor1_make_28(uint32_t object) {
    uint32_t made;
    if (!sor1_enemy_free(&made)) return;
    sor1_w8(made, 0x28u);
    sor1_w16(made + 0x42u, object & 0xFFFFu);
    sor1_w16(made + 0x30u, 0x0500u);
}

/* @routine $0100A4
 * Move an object by its speeds in X and depth. */
void sor1_move_street(uint32_t object) {
    sor1_w32(object + 0x10u, sor1_r32(object + 0x10u) + sor1_r32(object + 0x1Cu));
    sor1_w32(object + 0x14u, sor1_r32(object + 0x14u) + sor1_r32(object + 0x20u));
}

/* @routine $0162A4
 * Set an object's +$79 when a player's state is $16, $17, $42 or $43. */
void sor1_note_state(uint32_t object, uint8_t state) {
    if (state == 0x16u || state == 0x17u || state == 0x42u || state == 0x43u) sor1_w8(object + 0x79u, 1u);
}

/* @routine $0162C4
 * How far `player` is from the place `x` (D1); `depth` is how far in depth from the
 * object (D3), `facing` whether the player faces `x` (D5). */
uint16_t sor1_player_apart(uint32_t object, uint32_t player, uint16_t x, uint16_t *depth, bool *facing) {
    const int16_t dx = (int16_t)(uint16_t)(sor1_r16(player + 0x10u) - x);
    const int16_t dz = (int16_t)(uint16_t)(sor1_r16(object + 0x14u) - sor1_r16(player + 0x14u));
    *depth = (uint16_t)(dz < 0 ? -dz : dz);
    *facing = (dx >= 0) == ((sor1_r8(player + 9u) & 2u) != 0u);
    return (uint16_t)(dx < 0 ? -dx : dx);
}

/* @routine $0163B0
 * From state (+$30) 3 on, clear an object's +$6D, and but for state 9 its +$67 with bit
 * 2 of +1 set. */
void sor1_state_clear(uint32_t object) {
    const uint8_t state = sor1_r8(object + 0x30u);
    if (state < 3u) return;
    if (state != 9u) {
        sor1_w8(object + 0x67u, 0u);
        sor1_w8(object + 1u, sor1_r8(object + 1u) | 4u);
    }
    sor1_w8(object + 0x6Du, 0u);
}

/* @routine $016C6E
 * Put the object `part` with `of`, 4 in front in depth. It shows (bit 0 of +1 clear)
 * only for frames 3, 4, $C and $D of `of`, with the opposite of its facing bit (bit 1 of
 * +9); frames 3 and $C sound at their last call. */
void sor1_part_follow(uint32_t part, uint32_t of) {
    const uint8_t frame = sor1_r8(of + 0x0Au);
    const bool first = frame == 3u || frame == 4u, second = frame == 0x0Cu || frame == 0x0Du;
    const uint8_t flags = sor1_r8(part + 1u);
    sor1_w8(part + 1u, first || second ? flags & 0xFEu : flags | 1u);
    if (first || second) {
        sor1_w8(part + 9u, (uint8_t)((first ? 0x24u : 0x28u) | (~sor1_r8(of + 9u) & 2u)));
    }
    sor1_w16(part + 0x10u, sor1_r16(of + 0x10u));
    sor1_w16(part + 0x14u, (uint16_t)(sor1_r16(of + 0x14u) + 4u));
    sor1_w16(part + 0x18u, sor1_r16(of + 0x18u));
    if ((frame == 3u || frame == 0x0Cu) && sor1_r8(of + 0x0Du) == 1u) sor1_sound_queue(0xB4u);
}

/* @routine $016886
 * Two signed offsets, X (D1) and height (D2), for an object's type ($55 and up), from
 * the row `row` bytes into the table at $0168A4. */
void sor1_type_offsets(uint32_t object, uint16_t row, uint16_t *x, uint16_t *height) {
    const uint32_t at = 0x0168A4u + (uint32_t)(int32_t)(int16_t)row + (uint8_t)(sor1_r8(object) - 0x55u) * 2u;
    const uint8_t *pair = sor1_data(at, 2u);
    *x = (uint16_t)(int16_t)(int8_t)pair[0];
    *height = (uint16_t)(int16_t)(int8_t)pair[1];
    sor1_left_d2 = *height;
}

/* @routine $019D08
 * Begin stage 3's sea (sor1_stage_sounds()): four times, the first after 2 frames, then
 * every $38. */
void sor1_sea_start(void) {
    sor1_w8(0xFFFA55u, 4u);
    sor1_w16(0xFFFB50u, 0x0238u);
}

/* The camera's X times a band's fraction (+6 over +8). A result too big for a word
 * leaves the product. */
static uint16_t band_scroll(uint16_t x, uint32_t band) {
    const int32_t product = (int32_t)(int16_t)x * (int16_t)sor1_r16(band + 6u);
    const int32_t scroll = product / (int16_t)sor1_r16(band + 8u);
    return (uint16_t)(scroll < -0x8000 || scroll > 0x7FFF ? product : scroll);
}

/* @routine $0190EA
 * The horizontal scroll of a plane in bands (+$44 counts them, 18 bytes each from +$46),
 * as a word for each line at `lines`. In stage 5, plane B's bands move on by themselves
 * and the plane rolls up and down. Stage 3 stretches the words to eight lines each. */
void sor1_bands_scroll(uint32_t plane, uint32_t lines, uint16_t x) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    const bool moving = stage == 4u && (plane & 0xFFFFu) == 0xE100u;
    uint32_t band = plane + 0x46u;
    for (int32_t left = sor1_r16(plane + 0x44u); left >= 0; left--, band += 18u) {
        const uint32_t count = (uint32_t)sor1_r16(band) * 2u + 2u;
        uint16_t scroll;
        sor1_w16(band + 12u, sor1_r16(band + 10u));
        if (moving) {
            const uint16_t own = sor1_be16(sor1_data(0x019196u + (uint32_t)left * 2u, 2u));
            scroll = band_scroll((uint16_t)(own + sor1_r16(0xFFE002u) - sor1_r16(0xFFE006u)), band);
            sor1_w16(band + 10u, (uint16_t)(sor1_r16(band + 10u) + scroll));
        } else {
            scroll = band_scroll(x, band);
            sor1_w16(band + 10u, scroll);
        }
        sor1_w16(band + 14u, sor1_r16(plane + 0x0Eu));
        sor1_w16(band + 16u, sor1_r16(plane + 0x12u));
        for (uint32_t i = 0; i < count; i++, lines += 2u) {
            sor1_w16(lines, (uint16_t)((moving ? sor1_r16(lines) : 0u) - scroll));
        }
    }
    if (moving) {
        const uint32_t speed = sor1_r32(plane + 0xAAu), roll = sor1_r32(plane + 0xAEu) + speed;
        const uint8_t frames = (uint8_t)(sor1_r8(plane + 0xA8u) - 1u);
        sor1_w32(plane + 0xAEu, roll);
        sor1_w8(plane + 0xA8u, frames != 0u ? frames : sor1_r8(plane + 0xA9u));
        if (frames == 0u) sor1_w32(plane + 0xAAu, 0u - speed);
        sor1_w32(0xFFE012u, sor1_r32(0xFFE00Eu));
        sor1_w32(0xFFE00Eu, sor1_r32(0xFFE00Eu) + roll);
    } else if (stage == 2u) {
        const bool a = (plane & 0xFFFFu) == 0xE000u;
        const uint32_t from = a ? 0xFF5000u : 0xFF5400u;
        const uint32_t to = (a ? 0xFF5A00u : 0xFF5800u) - (sor1_r16(0xFFE00Eu) != 0u ? 6u : 0u);
        for (uint32_t i = 0; i < 256u; i++) sor1_w16(to + i * 2u, sor1_r16(from + i / 8u * 2u));
    }
}

/* @routine $007250
 * An object that does nothing. */
void sor1_object_idle(uint32_t object) { (void)object; }

/* @routine $006A60 */
void sor1_pickup_sound(void) { sor1_sound_queue(0xC7u); }

/* @routine $0072E2
 * Count +$50 down; at 0 go to state 3. */
void sor1_wait_state_3(uint32_t object) {
    const uint8_t left = (uint8_t)(sor1_r8(object + 0x50u) - 1u);
    sor1_w8(object + 0x50u, left);
    if (left == 0u) sor1_w16(object + 0x30u, 0x0300u);
}

/* @routine $00F996
 * Whether an object is no longer on the side of the screen's middle its +$77 says (1:
 * left); it then goes to state $10. */
bool sor1_side_changed(uint32_t object) {
    const int16_t middle = (int16_t)(uint16_t)(sor1_r16(0xFFE002u) + 0xA0u);
    const uint8_t side = middle < (int16_t)sor1_r16(object + 0x10u) ? 0u : 1u;
    if (side == sor1_r8(object + 0x77u)) return false;
    sor1_w16(object + 0x30u, 0x1000u);
    return true;
}
