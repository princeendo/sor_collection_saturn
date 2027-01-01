/* Batch 54: what happens to an enemy that is touched, two kinds of parts of bosses, the
 * scene with the last boss, and the load of a stage's tiles. */
#include "sor1_game.h"

enum { VDP_CTRL = 0xC00004 };

static void bits_clear(uint32_t address, uint8_t bits) { sor1_w8(address, sor1_r8(address) & (uint8_t)~bits); }
static void bits_set(uint32_t address, uint8_t bits) { sor1_w8(address, sor1_r8(address) | bits); }

/* Clear a bit and say whether it was set. */
static bool bit_take(uint32_t address, uint8_t bit) {
    const uint8_t before = sor1_r8(address);
    sor1_w8(address, before & (uint8_t)~bit);
    return (before & bit) != 0u;
}

/* Go to `state`, from its first step (+$5B). */
static void state_go(uint32_t object, uint8_t state) {
    sor1_w8(object + 0x5Bu, 0u);
    sor1_w8(object + 0x30u, state);
}

/* sor1_touch(), and the other one noted at +$5C when it is a player (type 1). */
static uint8_t touch_note(uint32_t object, uint32_t *other) {
    const uint8_t touch = sor1_touch(object);
    if (touch == 0u) return 0u;
    *other = sor1_r16(object + 0x3Eu);
    if (sor1_r8(*other) == 1u) sor1_w16(object + 0x5Cu, (uint16_t)*other);
    return touch;
}

/* @routine $0154E0
 * What an object does when it is touched, by how (sor1_touch()): 1, its own blow meets a
 * player; 2, it is hit; 3, it is held, by the player's +$7D; 4 and 5, a listed object hits
 * it. Returns the touch (D7), or 0 when it goes on as if there were none. */
uint8_t sor1_touched(uint32_t object) {
    uint32_t other;
    const uint8_t touch = touch_note(object, &other);
    switch (touch) {
    case 0:
        return 0u;
    case 1:
        switch (sor1_r8(object + 0x30u)) {
        case 3:
            sor1_w8(other + 0x7Cu, 0u);
            return 0u;
        case 0x0B:
            sor1_w8(other + 0x7Cu, 0u);
            break;
        case 7:
            sor1_w8(other + 0x7Du, 1u);
            break;
        default:
            bits_clear(object + 0x37u, 4u);
            state_go(object, 8u);
            sor1_w8(other + 0x7Cu, 1u);
            sor1_w8(other + 0x7Du, 2u);
            break;
        }
        break;
    case 2:
        sor1_sound_queue(0xB2u);
        sor1_w8(object + 0x30u, 4u);
        if (bit_take(object + 0x37u, 1u)) {
            state_go(object, 6u);
            sor1_thrown_speed(object);
            other = sor1_r16(object + 0x5Cu); /* sor1_thrown_speed() leaves A1 there */
        }
        sor1_hurt_thrown(object, sor1_r8(other + 0x34u));
        break;
    case 3: {
        const uint8_t state = sor1_data(0x0155B2u + sor1_r8(other + 0x7Du), 1u)[0];
        if ((state & 0x80u) == 0u) state_go(object, state);
        break;
    }
    default: {
        const int8_t type = (int8_t)sor1_r8(other);
        sor1_sound_queue(0xB2u);
        bits_clear(object + 0x37u, 2u);
        sor1_w8(object + 0x5Bu, 0u);
        if (type == 0x0C) {
            sor1_w8(object + 0x30u, 0x0Fu);
            break;
        }
        const uint8_t amount = type > 0x0C ? 1u : sor1_r8(other + 0x34u);
        sor1_w16(object + 0x32u, (uint16_t)(sor1_r16(object + 0x32u) - amount));
        sor1_w8(object + 0x30u, 6u);
        sor1_thrown_speed(object);
        break;
    }
    }
    return touch;
}

/* @routine $013ED8
 * The same for an object with other states: hit, it goes to state 8, or 9 when bit 0 of
 * +$37 is set; a listed object hits it for one more. */
void sor1_touched_13ed8(uint32_t object) {
    uint32_t other;
    const uint8_t touch = touch_note(object, &other);
    switch (touch) {
    case 0:
        return;
    case 1:
        sor1_w8(other + 0x7Du, 1u);
        return;
    case 2:
        sor1_sound_queue(0xB2u);
        state_go(object, 8u);
        if (bit_take(object + 0x37u, 1u)) {
            state_go(object, 9u);
            sor1_thrown_away(object);
            other = sor1_r16(object + 0x5Cu); /* sor1_thrown_away() leaves A1 there */
        }
        sor1_hurt_by(object, other);
        return;
    case 3: {
        const uint8_t state = sor1_data(0x013F5Eu + sor1_r8(other + 0x7Du), 1u)[0];
        if ((state & 0x80u) != 0u) return;
        state_go(object, state);
        sor1_w8(object + 0x58u, 0u);
        return;
    }
    default:
        sor1_sound_queue(0xB2u);
        sor1_w16(object + 0x32u, (uint16_t)(sor1_r16(object + 0x32u) - 1u));
        bits_clear(object + 0x37u, 1u);
        state_go(object, 9u);
        sor1_thrown_away(object);
        sor1_hurt_by(object, sor1_r16(object + 0x5Cu));
        return;
    }
}

/* sor1_touch() of a boss's part: the player that holds it lets go (3), the one it hits (1)
 * gets 1 in +$7D. */
static uint8_t part_touch(uint32_t part) {
    const uint8_t touch = sor1_touch(part);
    const uint32_t other = sor1_r16(part + 0x3Eu);
    if (touch == 3u) sor1_w8(other + 0x7Cu, 0u);
    if (touch == 1u) sor1_w8(other + 0x7Du, 1u);
    return touch;
}

/* @routine $017858
 * A boss's part of type $97: before the boss (+$6E); from its state 1 it goes when the boss leaves state 2. */
void sor1_boss_part_97_step(uint32_t part) {
    (void)part_touch(part);
    const uint32_t boss = sor1_r16(part + 0x6Eu);
    if (sor1_r8(part + 0x30u) == 0u) {
        if (sor1_r8(part + 0x0Du) == 1u && sor1_r8(part + 0x0Au) == 2u) {
            sor1_animation_start(part, 0x02EF62u, 0x3Cu);
            sor1_w8(part + 0x30u, 1u);
        }
    } else if (sor1_r8(boss + 0x30u) != 2u) {
        sor1_object_clear(part);
        return;
    }
    sor1_part_before(part, boss);
}

/* State 0 of the part of type $96: in the boss's hand, at the place that $0173A0 has for the boss's
 * picture (+8, +$A), or hidden. An animation of the place from $40 on throws it. */
static void part_96_held(uint32_t part, uint32_t boss) {
    bits_clear(part + 1u, 0x41u);
    const uint8_t *shows = sor1_data(0x017494u + (uint32_t)(sor1_r16(boss + 8u) >> 1), 1u);
    if (shows[0] == 0u) {
        bits_set(part + 1u, 0x41u);
        return;
    }
    const uint32_t pictures = 0x017494u + (uint32_t)((uint32_t)(sor1_r16(boss + 8u) >> 1 & 0xFF00u) | shows[0]);
    const uint8_t *place = sor1_data(0x0173A0u + sor1_data(pictures + sor1_r8(boss + 0x0Au), 1u)[0] * 4u, 4u);
    sor1_w16(part + 0x10u, (uint16_t)(sor1_r16(boss + 0x10u) + (uint16_t)(int8_t)place[0]));
    const uint16_t depth = (uint16_t)(sor1_r16(boss + 0x14u) + place[1]);
    sor1_w16(part + 0x14u, depth);
    /* the original keeps the upper byte of the depth in what it takes from the height */
    sor1_w16(part + 0x18u, (uint16_t)(sor1_r16(boss + 0x18u) - ((depth & 0xFF00u) | place[2])));
    const uint8_t animation = place[3];
    if (animation == sor1_r16(part + 8u)) return;
    if (animation >= 0x40u) {
        sor1_w32(part + 0x1Cu, animation == 0x40u ? 0x000E0000u : 0xFFF20000u);
        sor1_w32(part + 0x20u, 0x00048000u);
        sor1_w8(part + 0x30u, 1u);
        sor1_w8(part + 0x6Bu, 0x20u);
        sor1_sound_queue(0xB5u);
    }
    sor1_animation_start(part, 0x02E8B4u, animation);
}

/* @routine $017262
 * @inside $0173D8
 * @inside $0172B2
 * @inside $017320
 * @inside $01727A
 * @inside $017286
 * A boss's part of type $96, thrown and coming back to its line (+$52), by its state: 0 in
 * the hand, 1 out for +$6B frames, 2 back until it is outside the screen, 3 hit, for
 * +$7B frames. It goes when its boss has gone. */
void sor1_boss_part_96_step(uint32_t part) {
    const uint32_t boss = sor1_r16(part + 0x6Eu);
    if (sor1_r8(boss) == 0u) {
        sor1_object_clear(part);
        return;
    }
    const uint8_t state = sor1_r8(part + 0x30u);
    if (state == 0u) {
        part_96_held(part, boss);
        return;
    }
    if (state == 3u) {
        const uint8_t left = (uint8_t)(sor1_r8(part + 0x7Bu) - 1u);
        sor1_w8(part + 0x7Bu, left);
        if (left == 0u) sor1_object_clear(part);
        else sor1_boss_move(part);
        return;
    }
    if (part_touch(part) == 2u) {
        sor1_w8(part + 0x7Bu, 0x0Bu);
        sor1_w16(part + 0x24u, 0xFFF5u);
        sor1_w16(part + 0x20u, 4u);
        sor1_w32(part + 0x1Cu, 0u - (uint32_t)((int32_t)sor1_r32(part + 0x1Cu) >> 3));
        sor1_w8(part + 0x30u, 3u);
        sor1_sound_queue(0xB7u);
        return;
    }
    sor1_w32(part + 0x1Cu, sor1_r32(part + 0x1Cu) + (sor1_r16(part + 8u) == 0x40u ? 0u - 0x7000u : 0x7000u));
    if (state == 1u) {
        sor1_w32(part + 0x20u, sor1_r32(part + 0x20u) - 0x3000u);
        const uint8_t left = (uint8_t)(sor1_r8(part + 0x6Bu) - 1u);
        sor1_w8(part + 0x6Bu, left);
        if (left == 0u) {
            /* the original's "target" is the part's own +$64 */
            sor1_boss_x_to(part, part + 0x64u);
            sor1_boss_depth_to(part, part + 0x64u);
            sor1_w16(part + 0x52u, sor1_r16(part + 0x78u));
            sor1_w32(part + 0x1Cu, 0u);
            sor1_w32(part + 0x20u, 0u);
            sor1_w8(part + 0x30u, 2u);
            sor1_sound_queue(0xB5u);
        }
    } else {
        uint16_t off = (uint16_t)(sor1_r16(part + 0x14u) - sor1_r16(part + 0x52u));
        if ((off & 0x8000u) != 0u) off = (uint16_t)(0u - off);
        if (off < 4u) sor1_w32(part + 0x20u, 0u);
        else sor1_w32(part + 0x20u, sor1_r32(part + 0x20u) + (sor1_r8(part + 0x61u) != 0u ? 0u - 0x3000u : 0x3000u));
        const int16_t x = (int16_t)sor1_r16(part + 0x28u);
        if (x < -0x80 || x >= 0x2C0) {
            sor1_object_clear(part);
            return;
        }
    }
    sor1_boss_move(part);
}

/* The other language's (bit 7 of $FFFF44) or this one's. */
static uint32_t by_language(uint32_t other, uint32_t own) { return (sor1_r8(0xFFFF44u) & 0x80u) != 0u ? other : own; }
static void text_next(void) { sor1_w16(0xFFDE04u, (uint16_t)(sor1_r16(0xFFDE04u) + 1u)); }
static bool only_first(void) { return sor1_r8(0xFFFF18u) == 1u; }

/* @inside $0121DA
 * Begin to write a text of four lines, eight in the other font, of 25 cells: they are made at
 * $FF9000, and sent a letter at a time (text_letter()). `answer` is for
 * the boss in his chair ($FFFA78), and 0 leaves it. */
static void text_wide(uint8_t answer, uint32_t other, uint32_t own) {
    if (answer != 0u) sor1_w8(0xFFFA78u, answer);
    text_next();
    sor1_w16(0xFFDE08u, 0u);
    sor1_w16(0xFFDE0Au, 0x0202u);
    sor1_w32(0xFFDE20u, 0x520E0003u);
    sor1_w32(0xFFDE24u, 1u);
    sor1_text_lines(by_language(other, own), 0xFF9000u, 25u);
}

/* Every $FFDE0B frames queue the next letter, two cells one above the other, with a sound unless the lower is blank. */
static void text_letter(void) {
    const uint8_t wait = (uint8_t)(sor1_r8(0xFFDE0Au) - 1u);
    sor1_w8(0xFFDE0Au, wait);
    if (wait != 0u) return;
    sor1_w8(0xFFDE0Au, sor1_r8(0xFFDE0Bu));
    const uint16_t at = sor1_r16(0xFFDE08u);
    if (at >= by_language(100u, 50u)) {
        text_next();
        return;
    }
    const uint32_t cells = 0xFF9000u + at / 25u * 100u + at % 25u * 2u;
    const uint16_t line = at != 0u && at % 25u == 0u ? 0xCEu : 0u;
    sor1_w16(0xFFDE20u, (uint16_t)(sor1_r16(0xFFDE20u) + line + 2u));
    sor1_w16(0xFFDE28u, sor1_r16(cells));
    sor1_w16(0xFFDE2Au, sor1_r16(cells + 50u));
    sor1_w16(0xFFDE08u, (uint16_t)(at + 1u));
    sor1_w16(0xFFDE02u, 2u);
    if (sor1_r16(0xFFDE2Au) != 0x86D7u) sor1_sound_queue(0xA1u);
}

static void text_wait(void) {
    const uint16_t left = (uint16_t)(sor1_r16(0xFFDE0Cu) - 1u);
    sor1_w16(0xFFDE0Cu, left);
    if (left == 0u) text_next();
}

/* Move the window's edge ($FFDE06) a step up (-1) or down; true at its end. */
static bool window_move(uint16_t step, uint32_t from) {
    const uint16_t row = (uint16_t)(sor1_r16(0xFFDE06u) + step);
    sor1_w16(0xFFDE06u, row);
    if (row >= 6u) return true;
    sor1_dev_write(VDP_CTRL, 0x9200u + from + row, 2u);
    sor1_w16(0xFFDE02u, 1u);
    return false;
}

/* The player asked, or the second one for any other $FFFF18. */
static uint32_t asked(void) { return only_first() ? 0xFFB800u : 0xFFB880u; }

/* The question of a two-player game to one player: `keep` is that player's bit of $FFFF18, which
 * is only that while the text is made. */
static void ask(uint8_t keep, uint8_t back) {
    text_next();
    sor1_w8(0xFFFF18u, sor1_r8(0xFFFF18u) & keep);
    sor1_text_narrow(by_language(0x01256Au, 0x01227Eu));
    bits_set(0xFFFF18u, back);
}

/* @routine $011B4C
 * A frame of the last boss's scene, while $FFDE00 is set: its step $FFDE04 says what
 * happens, and whether the players hold still (bit 4 of +$59), by the table at $0120AA. */
void sor1_scene_step(void) {
    if (sor1_r8(0xFFDE00u) == 0u) return;
    const uint16_t step = sor1_r16(0xFFDE04u);
    const uint8_t hold = sor1_data(0x0120AAu + step, 1u)[0];
    if (hold == 2u) {
        sor1_w16(0xFFB854u, 0u);
        sor1_w16(0xFFB8D4u, 0u);
    }
    if (hold == 0u || hold == 2u) {
        bits_clear(0xFFB859u, 0x10u);
        bits_clear(0xFFB8D9u, 0x10u);
    } else {
        bits_set(0xFFB859u, 0x10u);
        bits_set(0xFFB8D9u, 0x10u);
    }
    switch (step) {
    case 0:
        sor1_w8(0xFFFA78u, 1u);
        if (by_language(1u, 0u) != 0u) sor1_w8(0xFFFA7Au, 1u);
        __attribute__((fallthrough));
    case 42:
        bits_clear(0xFFB84Bu, 0x40u);
        bits_clear(0xFFB8CBu, 0x40u);
        sor1_enigma_maps(by_language(6u, 4u));
        text_next();
        if (by_language(1u, 0u) == 0u) sor1_patterns_add(0x1Au);
        return;
    case 1:
    case 43:
        if (sor1_r32(0xFFDCD0u) == 0u) text_next();
        return;
    case 2:
    case 44:
        if (!window_move(1u, by_language(8u, 4u))) return;
        if (sor1_r8(0xFFFF36u) != 0u) sor1_w16(0xFFDE04u, 18u);
        text_next();
        return;
    case 3:
    case 7:
    case 14:
    case 21:
    case 26:
    case 36:
    case 47:
    case 62:
        sor1_w16(0xFFDE0Cu, 30u);
        text_next();
        text_wait();
        return;
    case 4:
    case 8:
    case 15:
    case 22:
    case 27:
    case 37:
    case 48:
    case 63:
        text_wait();
        return;
    case 5:
        sor1_w8(0xFFDE10u, 0u);
        if (sor1_r8(0xFFFF18u) == 3u) sor1_w16(0xFFDE04u, 24u);
        text_wide(0u, 0x012390u, 0x012286u);
        return;
    case 6:
    case 13:
    case 20:
    case 25:
    case 35:
    case 46:
    case 61:
        text_letter();
        return;
    case 9:
    case 49:
        text_next();
        bits_set(asked() + 0x59u, 0x10u);
        sor1_text_narrow(by_language(0x01256Au, 0x01227Eu));
        return;
    case 11:
    case 18:
    case 32:
    case 39:
    case 59:
        sor1_w8(0xFFDE0Eu, 1u);
        text_next();
        return;
    case 12:
        text_wide(0x21u, 0x0123E2u, 0x0122B2u);
        return;
    case 16:
    case 23:
        if (!window_move(0xFFFFu, 4u)) return;
        text_next();
        bits_clear(asked() + 0x59u, 0x10u);
        return;
    case 17: { /* a wall that breaks at once, of type $1A */
        uint32_t object;
        if (!bit_take(0xFFFA78u, 2u)) return;
        (void)sor1_free_d100(&object);
        sor1_w8(object, 0x1Au);
        sor1_w8(0xFFFF34u, 1u);
        sor1_w8(0xFFFF36u, 1u);
        return;
    }
    case 19:
        text_wide(0x31u, 0x01241Au, 0x0122D8u);
        return;
    case 24:
        sor1_w16(0xFFDE04u, 65u);
        sor1_w8(0xFFFA79u, 0u);
        return;
    case 28:
        ask(1u, 2u);
        return;
    case 29:
        ask(2u, 1u);
        return;
    case 33: { /* the two answers (bit 3): the same, or not */
        const uint8_t first = sor1_r8(0xFFB859u) & 8u;
        if (first != (sor1_r8(0xFFB8D9u) & 8u)) {
            text_next();
            sor1_w8(0xFFFA78u, 0x11u);
        } else {
            sor1_w16(0xFFDE04u, first == 0u ? 11u : 18u);
        }
        return;
    }
    case 34:
        sor1_w8(0xFFFA43u, 1u);
        sor1_stage_music();
        text_wide(0x51u, 0x0124C0u, 0x01232Cu);
        return;
    case 38:
        if (!window_move(0xFFFFu, 4u)) return;
        text_next();
        bits_clear(0xFFB859u, 0x10u);
        bits_clear(0xFFB8D9u, 0x10u);
        return;
    case 40:
        bits_set(0xFFDE0Eu, 2u);
        text_next();
        bits_clear(0xFFB84Bu, 0x40u);
        bits_clear(0xFFB8CBu, 0x40u);
        return;
    case 41: { /* one of the two has lost ($FFFF22, $FFFF25) */
        const bool first = sor1_r8(0xFFFF22u) != 0u;
        if (!first) {
            if (sor1_r8(0xFFFF25u) == 0u) return;
            sor1_w8(0xFFFA43u, 0u);
        }
        sor1_w8(0xFFFA56u, 1u);
        if (bit_take(first ? 0xFFB8CBu : 0xFFB84Bu, 0x40u)) text_next();
        return;
    }
    case 45:
        text_wide(0x41u, 0x01245Eu, 0x0122FEu);
        return;
    case 50:
        bits_clear(asked() + 0x59u, 0x28u);
        text_next();
        return;
    case 52:
        sor1_w16(0xFFDE04u, 11u);
        return;
    case 60:
        sor1_w8(0xFFDE10u, 1u);
        text_wide(0x61u, 0x012518u, 0x01235Cu);
        return;
    case 64:
        sor1_w16(0xFFDE04u, 18u);
        return;
    default:
        return;
    }
}

/* @routine $0110AC
 * Load a stage's tiles, maps and palette, and draw its panel, its time and four plain tiles. */
void sor1_stage_tiles(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    sor1_tiles_unpack((uint16_t)(stage + 12u));
    sor1_tiles_unpack(0x34210403u);
    sor1_tiles_unpack(0x3836u);
    sor1_enigma_maps(0x502u);
    sor1_tilemaps(2u);
    if (stage != 0u) sor1_tiles_unpack(0x39u);
    sor1_copy80(0xFF80F8u, 0xFF60A8u);
    sor1_w8(0xFFFA21u, 8u);
    sor1_w8(0xFFFA23u, 8u);
    sor1_w8(0xFFFA25u, 8u);
    sor1_w8(0xFFFA22u, 0u);
    sor1_copy128(0xFF8058u, 0xFF6008u);
    sor1_copy32(0xFF80D8u, 0xFF6088u);
    sor1_dev_write(VDP_CTRL, 0x9204u, 2u);
    sor1_palette_full(0x06F2F0u);
    sor1_w32(0xFF6000u, 0x50800003u);
    sor1_w16(0xFF6004u, 0x27u);
    sor1_w16(0xFF6006u, 2u);
    sor1_time_add(0x10u);
    sor1_dev_write(VDP_CTRL, 0x5F400003u, 4u);
    sor1_bar_tile_plain(0x33333333u);
    sor1_bar_tile_plain(0xEEEEEEEEu);
    sor1_dev_write(VDP_CTRL, 0x57C00003u, 4u);
    sor1_bar_tile_plain(0xFFFFFFFFu);
    sor1_dev_write(VDP_CTRL, 0x7E400003u, 4u);
    sor1_bar_tile_plain(0x11111111u);
}
