/* Batch 20: maps, tiles and copies, the players' states, the walk out of a stage, the
 * panel's time and how a stage's planes begin. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

/* @routine $0082D2
 * Unpack a map to work RAM: 8 bytes as they are, then an Enigma stream, with `add` added
 * to each of its words. The caller reads nothing back. */
void sor1_enigma_map(uint32_t src, uint32_t dst, uint16_t add) {
    const uint8_t *head = sor1_data(src, 8u);
    sor1_w32(dst, sor1_be32(head));
    sor1_w32(dst + 4u, sor1_be32(head + 4));
    sor1_enigma(src + 8u, dst + 8u, add);
}

/* @routine $00A63A
 * Unpack up to four sets of tiles to VRAM, one a byte of `list`, the low byte first: a
 * number in the table at $00A662, from 1, of a VDP command and a Nemesis stream; 0 is
 * none. Callers read nothing back. */
void sor1_tiles_unpack(uint32_t list) {
    for (uint32_t i = 0; i < 4u; i++, list >>= 8) {
        const uint32_t set = list & 0xFFu;
        if (set == 0u) continue;
        const uint8_t *entry = sor1_data(0x00A65Au + set * 8u, 8u);
        sor1_dev_write(VDP_CTRL, sor1_be32(entry), 4u);
        sor1_nemesis_vdp(sor1_be32(entry + 4));
    }
}

/* @routine $010400
 * Store `value` in eight longwords. Returns the address after them. */
uint32_t sor1_fill32(uint32_t dst, uint32_t value) {
    sor1_fill16(dst, value);
    sor1_fill16(dst + 16u, value);
    return dst + 32u;
}

/* @routine $019DA6
 * Send the horizontal scroll of the first line ($F400 in VRAM) from the planes' X, then
 * the rest of the planes (sor1_planes_send()). */
void sor1_planes_vblank(void) {
    sor1_dev_write(VDP_CTRL, 0x74000003u, 4u);
    sor1_dev_write(VDP_DATA, (uint16_t)(0u - sor1_r16(0xFFE002u)), 2u);
    sor1_dev_write(VDP_DATA, (uint16_t)(0u - sor1_r16(0xFFE102u)), 2u);
    sor1_planes_send();
}

/* @routine $0104B2
 * 72 bytes to the VDP data port. The caller reads nothing back. */
void sor1_cells_send72(uint32_t from) {
    const uint8_t *cells = sor1_data(from, 8u);
    sor1_dev_write(VDP_DATA, sor1_be32(cells), 4u);
    sor1_dev_write(VDP_DATA, sor1_be32(cells + 4), 4u);
    (void)sor1_tile_send2(from + 8u);
}

/* @routine $00B196
 * An object's next state (+$30), with an animation and first tile for it
 * (sor1_animation_set()). */
void sor1_state_next(uint32_t object, uint32_t animations, uint16_t offset, uint16_t tile) {
    sor1_w8(object + 0x30u, (uint8_t)(sor1_r8(object + 0x30u) + 1u));
    sor1_animation_set(object, animations, offset, tile);
}

/* @routine $001802
 * The select screens' part of the VBlank: the tile map numbered at $FFF906, if any, and
 * the changed cells of three objects. */
void sor1_select_send(void) {
    const uint8_t map = sor1_r8(0xFFF906u);
    if (map != 0u) sor1_tilemaps(map);
    sor1_select_cells(0xFFB900u, 0x70000082u, 0x74000082u);
    sor1_select_cells(0xFFB980u, 0x78000082u, 0x7C000082u);
    sor1_select_cells(0xFFBA00u, 0x50000083u, 0x54000083u);
}

/* @routine $002EF2
 * A player's new state (sor1_state_set()), unless it is in it. Then, with bit 1 of +$58
 * set, clear it and take the frame and its time kept at +$5A and +$5B. */
void sor1_state_set_kept(uint32_t player, uint8_t state) {
    if (sor1_r8(player + 0x30u) == state) return;
    sor1_state_set(player, state);
    const uint8_t flags = sor1_r8(player + 0x58u);
    if ((flags & 2u) == 0u) return;
    sor1_w8(player + 0x58u, flags & 0xFDu);
    sor1_w8(player + 0x0Au, sor1_r8(player + 0x5Au));
    sor1_w8(player + 0x0Du, sor1_r8(player + 0x5Bu));
}

/* @routine $003B4E
 * Take back a player's step in depth (+$20) when the ground there is of kind 1 and higher
 * than 8 above it. Not in stage 7. The original jumps through a table of four kinds. */
void sor1_depth_stop(uint32_t player) {
    const uint32_t step = sor1_r32(player + 0x20u);
    if (step == 0u || sor1_r16(0xFFFF02u) == 6u) return;
    uint16_t height;
    const uint8_t kind = sor1_ground_here(player, &height);
    if (height >= (uint16_t)(sor1_r16(player + 0x18u) - 8u) || kind != 1u) return;
    sor1_w32(player + 0x14u, sor1_r32(player + 0x14u) - step);
    sor1_w32(player + 0x20u, 0u);
}

/* @routine $003FA2
 * In stage 7, bit 4 of a player's +1: set over ground of height $1000, unless bit 0 of
 * +$4B is set. */
void sor1_ground_flag(uint32_t player) {
    if (sor1_r16(0xFFFF02u) != 6u) return;
    const uint8_t flags = sor1_r8(player + 1u) & 0xEFu;
    sor1_w8(player + 1u, flags);
    if ((sor1_r8(player + 0x4Bu) & 1u) != 0u) return;
    uint16_t height;
    (void)sor1_ground_here(player, &height);
    if (height == 0x1000u) sor1_w8(player + 1u, flags | 0x10u);
}

/* The rest of sor1_blow_mark(), from $00465A, for moves $34 and $36: these always test
 * who is behind and have places in the table at $004710. */
static void mark_make(uint32_t player) {
    uint32_t mark;
    if (!sor1_free_d100(&mark)) return;
    const uint32_t move = sor1_r16(player + 8u) >> 1 & 0xFFFEu;
    const bool left = (sor1_r8(player + 9u) & 2u) != 0u;
    const uint16_t x = sor1_r16(player + 0x10u);
    if (left ? x < move : sor1_r16(0xFF0000u + sor1_r16(player + 0x7Eu) + 0x10u) < x) return;
    const uint32_t who = sor1_r8(player + 0x50u);
    const uint32_t blows = 0x00423Cu + (uint32_t)(int16_t)sor1_be16(sor1_data(0x00423Cu + move, 2u));
    const uint8_t row = (uint8_t)(sor1_data(blows + who, 1u)[0] + sor1_r8(player + 0x0Au));
    sor1_w8(mark + 0x50u, sor1_data(blows + 3u + row, 1u)[0] >> 4);
    sor1_w8(mark, 0x49u);
    sor1_w16(mark + 0x10u, sor1_r16(player + 0x10u));
    sor1_w16(mark + 0x14u, sor1_r16(player + 0x14u));
    sor1_w16(mark + 0x18u, sor1_r16(player + 0x18u));
    sor1_w8(mark + 1u, sor1_r8(mark + 1u) | (sor1_r8(player + 1u) & 0x10u));
    const uint16_t places = sor1_be16(sor1_data(0x004710u + move, 2u));
    const uint8_t *place = sor1_data(0x004710u + (places & 0x7FFFu) + who * 2u, 2u);
    const int32_t dx = left ? -(int8_t)place[0] : (int8_t)place[0];
    sor1_w16(mark + 0x10u, (uint16_t)(sor1_r16(mark + 0x10u) + dx));
    sor1_w16(mark + 0x18u, (uint16_t)(sor1_r16(mark + 0x18u) + (int8_t)place[1]));
}

/* @routine $004620
 * The same mark as sor1_blow_mark()'s, without a blow that hit, in animations $68 and
 * $6C (+8) when a new frame begins (+$51): frame 0 of $68, and of $6C frame 1, or 3 for
 * character 2. */
void sor1_frame_mark(uint32_t player) {
    const uint8_t animation = sor1_r8(player + 9u) & 0xFCu;
    if (animation != 0x68u && animation != 0x6Cu) return;
    const uint8_t frame = animation == 0x68u ? 0u : sor1_r8(player + 0x50u) == 2u ? 3u : 1u;
    if (sor1_r8(player + 0x51u) != 0u && sor1_r8(player + 0x0Au) == frame) mark_make(player);
}

/* The end of sor1_player_lead(), from $0051AC: `press` in place of a player's pad. */
static void press_pad(uint32_t player, uint16_t press) {
    const uint32_t pad = (player & 0xFFFFu) == 0xB800u ? 0xFFFC04u : 0xFFFC08u;
    sor1_w16(player + 0x54u, (sor1_r16(player + 0x54u) & 0x8080u) | press);
    sor1_w16(pad, (sor1_r16(pad) & 0x8080u) | press);
}

/* @routine $00502C
 * While $FFFA73 is set, lead a player who stands on the ground out to the left, in place
 * of its pad: to X under $380 (then bit 6 of +$4B), to depth $4C-$4F (bit 5), then left
 * for $80 calls ($FFFA74), which end with a fade ($FFFA71, $FFFB0C). */
void sor1_player_leave(uint32_t player) {
    enum { UP = 0x0101, DOWN = 0x0202, LEFT = 0x0404 };
    if (sor1_r8(0xFFFA73u) == 0u) return;
    sor1_w16(player + 0x7Cu, 0u);
    if (sor1_r16(player + 0x4Cu) != 0u) {
        sor1_w16(player + 0x4Cu, 0u);
        sor1_w8(player + 0x30u, 3u);
    }
    if (sor1_r32(player + 0x24u) != 0u) return;
    uint8_t reached = sor1_r8(player + 0x4Bu);
    if ((reached & 0x20u) == 0u) {
        if ((reached & 0x40u) == 0u) {
            if (sor1_r16(player + 0x10u) >= 0x380u) {
                press_pad(player, LEFT);
                return;
            }
            reached |= 0x40u;
            sor1_w8(player + 0x4Bu, reached);
        }
        const uint16_t depth = sor1_r16(player + 0x14u);
        if (depth < 0x4Cu || depth >= 0x50u) {
            press_pad(player, depth < 0x4Cu ? DOWN : UP);
            return;
        }
        sor1_w8(player + 0x4Bu, reached | 0x20u);
        sor1_w8(0xFFFA74u, 0x80u);
    }
    const uint8_t left = (uint8_t)(sor1_r8(0xFFFA74u) - 1u);
    sor1_w8(0xFFFA74u, left);
    if (left != 0u) {
        press_pad(player, LEFT);
        return;
    }
    sor1_w8(0xFFFA71u, 1u);
    sor1_w16(0xFFFB0Cu, 0x40u);
}

/* @routine $01046C
 * Copy 80 bytes. The caller reads nothing back. */
void sor1_copy80(uint32_t from, uint32_t to) {
    for (uint32_t i = 0; i < 80u; i += 16u) sor1_copy16(from + i, to + i);
}

/* @routine $010CA8
 * Add entry `index` of sor1_decimal_add()'s table to the time ($FFFB01), and show it. At 0
 * the time is over: $FFFA52, $FFFA49 and $FFFA4A, and a sound. */
void sor1_time_add(uint16_t index) {
    sor1_decimal_add(0xFFFB02u, index);
    if (sor1_r8(0xFFFB01u) == 0u) {
        sor1_w8(0xFFFA52u, 1u);
        sor1_w8(0xFFFA49u, 3u);
        sor1_w8(0xFFFA4Au, 0xFFu);
        sor1_sound_queue(0xE1u);
    }
    sor1_panel_number(0xFFFB01u);
}

/* @routine $010F30
 * sor1_tile_rows_send() with whole rows of four tiles. */
void sor1_tile_rows_send4(uint32_t list, uint32_t tiles, uint16_t last) { sor1_tile_rows_send(list, tiles, last, 3u); }

/* @routine $0112C0
 * Begin the picture that sor1_flash_step() moves, which only stage 3 has ($FFFA0C): its
 * maps to $FF8000, picture 0, and 5 calls for each. */
void sor1_picture_start(void) {
    if (sor1_r16(0xFFFF02u) != 2u) {
        sor1_w8(0xFFFA0Cu, 0u);
        return;
    }
    sor1_w8(0xFFFA0Cu, 1u);
    sor1_w16(0xFFFA0Au, 0x0505u);
    sor1_w16(0xFFFB1Au, 0u);
    sor1_enigma(0x065976u, 0xFF8000u, 0u);
}

/* @routine $0195F6
 * Set the time ($FFFB01, BCD) and show it: 40, or 50 from part 3 ($FFFF04), in stages 1
 * to 4; 60 in stage 8; else 50. $FFFB58 counts the frames of a unit, 90. */
void sor1_time_start(void) {
    const uint16_t stage = sor1_r16(0xFFFF02u);
    uint16_t time = 0x50u;
    if (stage < 4u && sor1_r16(0xFFFF04u) < 3u) time = 0x40u;
    if (stage == 7u) time = 0x60u;
    sor1_w16(0xFFFB00u, time);
    sor1_w16(0xFFFB58u, 0x5Au);
    sor1_panel_number(0xFFFB01u);
}

/* @routine $019922
 * Begin a plane with its block map at `map`: from `list` its width and height in blocks,
 * its kind (+$42), X, Y and first word, and by its kind the limits of its X and Y at
 * $01998A (plane A of stage 7 has the next kind's); then sor1_strips_map(). Returns the
 * end of what it read from `list`, where the second plane goes on. */
uint32_t sor1_plane_start(uint32_t plane, uint32_t list, uint32_t map) {
    const uint8_t *head = sor1_data(list, 12u);
    const uint16_t kind = sor1_be16(head + 4), stage = sor1_r16(0xFFFF02u);
    const bool plane_a = (plane & 0xFFFFu) == 0xE000u;
    sor1_w32(plane + 0x2Au, map);
    sor1_w16(plane + 0x2Eu, sor1_be16(head));
    sor1_w16(plane + 0x30u, sor1_be16(head + 2));
    sor1_w16(plane + 0x42u, kind);
    const uint8_t *limits = sor1_data(0x01998Au + (kind + (stage == 6u && plane_a ? 1u : 0u)) * 8u, 8u);
    sor1_w16(plane + 0x26u, sor1_be16(limits));
    sor1_w16(plane + 0x22u, sor1_be16(limits + 2));
    sor1_w16(plane + 0x1Eu, sor1_be16(limits + 4));
    sor1_w16(plane + 0x1Au, sor1_be16(limits + 6));
    const uint16_t x = sor1_be16(head + 6), y = sor1_be16(head + 8);
    sor1_w16(plane + 2u, x);
    sor1_w16(plane + 6u, x);
    sor1_w16(plane + 0x0Eu, y);
    sor1_w16(plane + 0x12u, y);
    sor1_w16(plane, sor1_be16(head + 10));
    sor1_strips_map(plane, (uint16_t)(stage * 4u + (plane_a ? 0u : 2u)), map);
    return list + 12u;
}
