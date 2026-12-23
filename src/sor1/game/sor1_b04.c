/* Batch 4: a stage's palettes, the players' frames, speed and movement, and the
 * objects that stop them. */
#include "sor1_game.h"

/* A palette of the table at $01FACC, named by its number. */
static uint32_t palette_at(uint32_t number) {
    const uint32_t table = 0x01FACCu;
    return table + (uint32_t)(int16_t)sor1_be16(sor1_data(table + number * 2u, 2u));
}

/* @routine $000F46
 * A stage's palettes, from the list at `list`, into `palette` ($FFF400, or $FFF480
 * for a fade to come). The original takes the loader, $01053E or $010538, in A5. */
void sor1_stage_palettes(uint32_t list, uint32_t palette) {
    const uint8_t *at = sor1_data(list, 6u);
    sor1_w32(0xFFFA60u, sor1_be32(at));
    sor1_w16(0xFFFA6Au, sor1_be16(at + 4));
    sor1_w8(0xFFFA6Au, sor1_r8(0xFFFA6Au) & 0x0Fu);
    const uint32_t first = at[4], last = at[5];
    if ((first & 0x80u) != 0u) {
        const uint32_t entry = sor1_be32(sor1_data(0x01C3A8u + (first & 0x7Fu) * 6u + 2u, 4u));
        (void)sor1_palette_words(sor1_be32(sor1_data(entry, 4u)), palette);
    } else {
        if ((first >> 4) != 0u) {
            const uint32_t number = (first >> 4) + 8u;
            sor1_w8(0xFFFA6Cu, (uint8_t)number);
            (void)sor1_palette_words(palette_at(number), palette);
        }
        const uint32_t pair = palette_at(first & 0x0Fu);
        (void)sor1_palette_words(pair + (uint32_t)(int16_t)sor1_be16(sor1_data(pair, 2u)), palette);
    }
    const uint32_t pair = palette_at(last);
    (void)sor1_palette_words(pair + (uint32_t)(int16_t)sor1_be16(sor1_data(pair + 2u, 2u)), palette);
}

/* @routine $0032D8
 * +$7D from the player's state (+$30); a negative entry of the table gives 0. */
void sor1_state_7d(uint32_t player) {
    const uint8_t v = sor1_data(0x0032F2u + (sor1_r8(player + 0x30u) >> 1), 1u)[0];
    sor1_w8(player + 0x7Du, v < 0x80u ? v : 0u);
}

/* A speed of the tables at $003664: a signed byte of 1/16 pixels. */
static uint32_t speed(uint32_t at) {
    return (uint32_t)((int32_t)(int8_t)sor1_data(at, 1u)[0] * 0x1000);
}

/* @routine $003614
 * The speeds that begin a player's state (+$30): X (+$1C), turned round when it
 * faces left (bit 0) and kept when bit 2 of +$58 is set, which clears it; and depth
 * (+$20). */
void sor1_state_speed(uint32_t player) {
    const uint32_t table = sor1_be32(sor1_data(0x003664u + sor1_r8(player + 0x50u) * 4u, 4u));
    const uint8_t state = sor1_r8(player + 0x30u), flags = sor1_r8(player + 0x58u);
    sor1_w8(player + 0x58u, flags & 0xFBu);
    if ((flags & 4u) == 0u) {
        const uint32_t x = speed(table + (state & 0xFEu));
        sor1_w32(player + 0x1Cu, (state & 1u) != 0u ? 0u - x : x);
    }
    sor1_w32(player + 0x20u, speed(table + (state & 0xFEu) + 1u));
}

/* @routine $003886
 * The downward speed (+$24) is at most 12. */
void sor1_fall_limit(uint32_t object) {
    if ((int32_t)sor1_r32(object + 0x24u) >= 0xC0000) sor1_w32(object + 0x24u, 0xC0000u);
}

/* @routine $003936
 * +$51 set, and the bits of +$58 that the player's state (+$30) does not keep
 * cleared. */
void sor1_state_flags(uint32_t player) {
    sor1_w8(player + 0x51u, 1u);
    const uint8_t keep = sor1_data(0x00394Eu + (sor1_r8(player + 0x30u) >> 1), 1u)[0];
    sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) & keep);
}

/* @routine $0039C6
 * Count +$5C down while bit 0 of +$59 is set; at 0, clear it and bits 4 and 5 of
 * +$58. */
void sor1_flags_expire(uint32_t player) {
    const uint8_t on = sor1_r8(player + 0x59u);
    if ((on & 1u) == 0u) return;
    const uint8_t left = (uint8_t)(sor1_r8(player + 0x5Cu) - 1u);
    sor1_w8(player + 0x5Cu, left);
    if (left != 0u) return;
    sor1_w8(player + 0x58u, sor1_r8(player + 0x58u) & 0xCFu);
    sor1_w8(player + 0x59u, on & 0xFEu);
}

/* @routine $003B12
 * The two bytes at +2 of the current frame (+$A) of the current animation (+8). */
void sor1_frame_box(uint32_t object) {
    uint32_t at = sor1_r32(object + 4u);
    at += (uint32_t)(int16_t)sor1_be16(sor1_data(at + (uint32_t)(int16_t)sor1_r16(object + 8u), 2u));
    const uint16_t frame = sor1_be16(sor1_data(at + 2u + sor1_r8(object + 0xAu) * 2u, 2u));
    const uint8_t *box = sor1_data(at + (frame & 0x7FFFu) + ((frame & 0x8000u) != 0u ? 3u : 1u), 2u);
    sor1_w8(object + 2u, box[0]);
    sor1_w8(object + 3u, box[1]);
}

/* @routine $003BAE
 * Whether `solid` stops `object` at X `x` and depth `z`. If it does, the object's
 * last step is taken back, and one that moved in X alone is put at the solid's side
 * and stopped. A type $45 in motion stops a player (type 1) and changes nothing. */
bool sor1_solid_stops(uint32_t object, uint32_t solid, uint16_t x, uint16_t z) {
    const uint8_t type = sor1_r8(solid);
    if (sor1_r8(object) == 1u && type == 0x45u && sor1_r32(solid + 0x1Cu) != 0u) return true;
    const uint32_t row = type == 0x11u || type == 0x19u ? 0u : type == 0x18u ? 1u : type == 0x1Du ? 2u : type == 0x1Fu ? 3u : 4u;
    const uint8_t *size = sor1_data(0x003C6Au + row * 8u, 8u); /* X: from, width; depth: from, width */
    const uint16_t left = (uint16_t)(sor1_r16(solid + 0x10u) + sor1_be16(size));
    const uint16_t right = (uint16_t)(left + sor1_be16(size + 2));
    const uint16_t back = (uint16_t)(sor1_r16(solid + 0x14u) + sor1_be16(size + 4));
    const uint16_t front = (uint16_t)(back + sor1_be16(size + 6));
    if (left >= x || x >= right || back >= z || z >= front) return false;
    sor1_w32(object + 0x10u, sor1_r32(object + 0x10u) - sor1_r32(object + 0x1Cu));
    sor1_w32(object + 0x14u, sor1_r32(object + 0x14u) - sor1_r32(object + 0x20u));
    if (sor1_r32(object + 0x20u) == 0u) {
        /* Read again: an object that meets itself has just been moved. */
        const uint16_t at = sor1_r16(solid + 0x10u);
        const uint16_t side = at < sor1_r16(object + 0x10u) ? (uint16_t)(right - left) : 0u;
        sor1_w16(object + 0x10u, (uint16_t)(at + sor1_be16(size) + side));
    }
    sor1_w32(object + 0x20u, 0u);
    sor1_w32(object + 0x1Cu, 0u);
    return true;
}

/* @routine $003B8A
 * The first of the 66 objects from $FFB900 that is solid (bit 0 of +$3A) and stops
 * `object`, in `solid`; false when none does. */
bool sor1_solid_find(uint32_t object, uint32_t *solid) {
    const uint16_t x = sor1_r16(object + 0x10u), z = sor1_r16(object + 0x14u);
    *solid = 0xFFB900u;
    for (uint32_t i = 0; i < 66u; i++, *solid += 0x80u) {
        if ((sor1_r8(*solid + 0x3Au) & 1u) != 0u && sor1_solid_stops(object, *solid, x, z)) return true;
    }
    return false;
}

/* @routine $0041EA
 * What the current frame (+$A) of a player's hit does, from the table at $00423C by
 * animation (+8) and character (+$50): the strength (+$34, three times as much while
 * $FFFA43 is set) and the kind (+$42). */
void sor1_hit_data(uint32_t player) {
    const uint32_t tables = 0x00423Cu;
    const uint16_t half = sor1_r16(player + 8u) >> 1;
    const uint32_t table = tables + (uint32_t)(int16_t)sor1_be16(sor1_data(tables + (half & 0xFFFEu), 2u));
    const uint32_t high = half & 0xFF00u;
    const uint8_t first = sor1_data(table + (high | sor1_r8(player + 0x50u)), 1u)[0];
    uint8_t hit = sor1_data(table + (high | (uint8_t)(first + sor1_r8(player + 0xAu))) + 3u, 1u)[0];
    if (sor1_r8(0xFFFA43u) != 0u) hit = (uint8_t)((hit & 0xF0u) + (hit & 0x0Fu) * 3u);
    sor1_w8(player + 0x34u, hit & 0x0Fu);
    sor1_w8(player + 0x42u, (uint8_t)((sor1_r8(player + 0x42u) & 0xFEu) | (hit >> 4)));
}

/* @routine $00442C
 * Move a player by its speeds, unless it is in animation $14 with bit 7 of +$59
 * set. */
void sor1_player_move(uint32_t player) {
    if ((sor1_r16(player + 8u) & 0xFFFCu) == 0x14u && (sor1_r8(player + 0x59u) & 0x80u) != 0u) return;
    for (uint32_t axis = 0; axis < 12u; axis += 4u) {
        sor1_w32(player + 0x10u + axis, sor1_r32(player + 0x10u + axis) + sor1_r32(player + 0x1Cu + axis));
    }
}
