/* Batch 47, cold: what the opening and the ending put in the VDP first. */
#include "sor1_game.h"
SOR1_COLD_CODE

enum { VDP_CTRL = 0xC00004, VERSION = 0xA10001 };

/* `size` bytes of tiles to the VDP's data port. */
static void tiles_send(uint32_t from, uint32_t size) {
    for (const uint32_t end = from + size; from < end;) from = sor1_tile_send(from);
}

static void clear(uint32_t from, uint32_t end) {
    for (; from < end; from += 0x80u) sor1_object_clear(from);
}

/* @routine $00B3C6
 * The ending with the staff's names: its tiles; $FFFA0E is 3 after it. */
void sor1_ending_load(void) {
    sor1_vdp_clear();
    sor1_vdp_story();
    sor1_tiles_unpack(0x2E2D2C2Bu);
    sor1_tiles_unpack(0x302Fu);
    sor1_story_unpack(0u);
    sor1_story_unpack(13u);
    tiles_send(0xFF0000u, 0x600u);
    clear(0xFF0620u, 0xFF0C20u);
    sor1_text_settings(1u);
    sor1_w8(0xFFFA0Eu, 3u);
}

/* @routine $00B42E
 * The opening and the title: their tiles, with those of the console's region, and two maps. */
void sor1_opening_load(void) {
    sor1_vdp_clear();
    clear(0xFF0000u, 0xFFDA00u);
    sor1_vdp_story();
    sor1_w16(0xFFF402u, 0x0EEEu);
    sor1_w16(0xFFF418u, 0x0888u);
    for (uint16_t i = 6u; i-- != 0u;) sor1_story_unpack(i);
    sor1_dev_write(VDP_CTRL, 0x40000000u, 4u);
    tiles_send(0xFF0000u, 0xC00u);
    sor1_dev_write(VDP_CTRL, 0x5AC00000u, 4u);
    tiles_send(0xFF0BE0u, 0x5900u);
    const bool japanese = (sor1_dev_read(VERSION, 1u) & 0x80u) == 0u;
    sor1_story_unpack(japanese ? 8u : 6u);
    sor1_story_unpack(japanese ? 9u : 7u);
    sor1_dev_write(VDP_CTRL, 0x49A00002u, 4u);
    tiles_send(0xFF0000u, 0x1A80u);
    sor1_story_unpack(10u);
    clear(0xFF5E00u, 0xFF6200u);
    clear(0xFFE400u, 0xFFE500u);
    sor1_story_unpack(11u);
    sor1_story_unpack(12u);
    for (uint32_t map = 2u; map-- != 0u;) sor1_story_map(map, 0x20D6u, 0x800000u);
    sor1_text_settings(0u);
    sor1_tiles_unpack(0x25u);
}
