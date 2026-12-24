/* Batch 55: the panel's side of the second player, and the loads of a stage's planes and of
 * the count of its score. */
#include "sor1_game.h"

enum { VDP_DATA = 0xC00000, VDP_CTRL = 0xC00004 };

static void bits_clear(uint32_t address, uint8_t bits) { sor1_w8(address, sor1_r8(address) & (uint8_t)~bits); }
static void bits_set(uint32_t address, uint8_t bits) { sor1_w8(address, sor1_r8(address) | bits); }

/* The panel's three lines for a second player who is not there: from the text at $011738, or the
 * other at $01171C. */
static void panel_lines(uint32_t text) {
    sor1_text_cells_t at = {text, 0xFF6038u};
    for (uint32_t i = 0; i < 3u; i++) {
        at = sor1_text_cells(at.text, at.to);
        at.to += 2u;
    }
}

/* Before $0116AA: the second player's side while they are not in the game. False when the
 * original returns from the whole routine. */
static bool panel_second(void) {
    if (sor1_r16(0xFFFA1Au) != 0u || sor1_r8(0xFFFF25u) != 0u || sor1_r16(0xFFFF02u) == 7u) return true;
    if (sor1_r8(0xFFFF2Au) == 0u && sor1_r8(0xFFFC0Au) != 0u) {
        if (sor1_r8(0xFFB880u) != 0u) return false;
        panel_lines(0x011738u);
        return true;
    }
    if ((sor1_r8(0xFFFF18u) & 2u) != 0u) return true;
    if (sor1_r8(0xFFB800u) == 0x0Fu) {
        if (sor1_r8(0xFFB880u) == 0x0Fu) return true;
        sor1_panel_cells_off_2();
        return true;
    }
    if (sor1_r8(0xFFB880u) == 0x0Fu) return true;
    const uint8_t wait = (uint8_t)(sor1_r8(0xFFFA21u) - 1u);
    sor1_w8(0xFFFA21u, wait);
    if (wait != 0u) return true;
    sor1_w8(0xFFFA21u, 8u);
    if ((sor1_r8(0xFFFC08u) & 0x80u) == 0u) {
        const uint8_t before = sor1_r8(0xFFFA22u);
        sor1_w8(0xFFFA22u, before ^ 1u);
        panel_lines((before & 1u) != 0u ? 0x011738u : 0x01171Cu);
        return true;
    }
    /* Start on pad 2: the second player joins, as who the first is not ($01167E) */
    const uint8_t who = sor1_data(0x01167Eu + sor1_r8(0xFFFF1Eu), 1u)[0];
    bits_set(0xFFFF18u, 2u);
    sor1_w8(0xFFB8D0u, who);
    sor1_w8(0xFFFF1Fu, who);
    sor1_w8(0xFFFF24u, 2u);
    sor1_w8(0xFFB880u, 1u);
    bits_set(0xFFB8D9u, 4u);
    bits_set(0xFFB881u, 1u);
    panel_lines(0x011738u);
    return true;
}

/* @routine $0115CC
 * The panel's side of a second player who is not in the game, who can join with Start; then the
 * score, blinking, of each player who has lost ($FFFF22, $FFFF25). */
void sor1_panel_join(void) {
    if (!panel_second()) return;
    if (sor1_r8(0xFFFF22u) != 0u) {
        sor1_score_cells_1();
        sor1_player_label(0xFFFFB800u);
        sor1_blink_cells(0xFFFA23u, 0xFF605Au);
    }
    if (sor1_r8(0xFFFF25u) != 0u) {
        sor1_score_cells(0xFFFFB880u);
        sor1_player_label(0xFFFFB880u);
        sor1_blink_cells(0xFFFA25u, 0xFF608Eu);
    }
}

/* A player who is not playing (neither 0 nor 1 in +0) is out of the game: 1 at `lost`. */
static void player_out(uint32_t player, uint32_t lost, uint8_t bit) {
    if (sor1_r8(player) <= 1u) return;
    sor1_w8(lost, 1u);
    sor1_w8(player, 0u);
    bits_clear(0xFFFF18u, bit);
}

/* @routine $0181EA
 * Begin the count of a stage's score (state 4 of $FFFF06): its music, tiles, palette and
 * numbers: at $FFFC3C the special attacks left and one, at $FFFC42 the time left, at $FFFC45 the level,
 * and after stage 8 the score for each life left. With neither player the original crashes: the
 * caller ends that game (D-143). */
void sor1_bonus_start(void) {
    player_out(0xFFB800u, 0xFFFF22u, 1u);
    player_out(0xFFB880u, 0xFFFF25u, 2u);
    sor1_sound_queue(0x8Eu);
    sor1_tiles_unpack(0x20u);
    sor1_panel_tiles();
    (void)sor1_fill128(0xFFF480u, 0u);
    sor1_panel_palette();
    sor1_dev_write(VDP_CTRL, 0x70000003u, 4u);
    sor1_dev_write(VDP_DATA, 0u, 4u);
    sor1_w32(0xFFDA00u, 0u);
    sor1_palette_full(0x01DC0Au);
    sor1_w16(0xFFFB0Cu, 0x40u);
    bits_clear(0xFFFA05u, 0x40u);
    sor1_w8(0xFFF500u, 0u);
    sor1_w16(0xFFFB4Cu, 0u);
    sor1_w8(0xFFFA77u, 0u);
    sor1_w8(0xFFDE00u, 0u);
    sor1_w16(0xFFFF06u, 4u);
    sor1_w16(0xFFE000u, 1u);
    sor1_dev_write(VDP_CTRL, 0x8B00u, 2u);
    const uint8_t playing = sor1_r8(0xFFFF18u);
    uint8_t scores = 0u;
    if ((playing & 1u) != 0u) scores = sor1_r8(0xFFFF21u);
    if ((playing & 2u) != 0u) scores = (uint8_t)(scores + sor1_r8(0xFFFF24u));
    sor1_w32(0xFFFC3Cu, ((uint32_t)scores << 16) + 0x10000u);
    sor1_w8(0xFFFC42u, sor1_r8(0xFFFB01u));
    const uint8_t level = sor1_r8(0xFFFFC7u);
    sor1_w8(0xFFFC45u, level);
    if (sor1_r16(0xFFFF02u) == 7u) {
        const uint16_t entry = sor1_be16(sor1_data(0x018334u + level * 2u, 2u));
        sor1_score_add_times(0xFFFC4Cu, entry, sor1_r8(0xFFFF20u));
        sor1_score_add_times(0xFFFC50u, entry, sor1_r8(0xFFFF23u));
    }
    if (playing == 1u) sor1_panel_cells_off_2();
    else if (playing == 2u) sor1_panel_cells_off_1();
}

/* @routine $019848
 * Load the planes of stage $FFFF02 from the list its word at $05F5B8 leads to: two
 * sets of tiles (a VDP command and a Kosinski stream each), three maps, a palette and what
 * sor1_plane_start() reads for each plane; then draw both. */
void sor1_planes_load(void) {
    const uint32_t stage = (uint32_t)sor1_r16(0xFFFF02u) * 2u;
    sor1_planes_data_clear();
    uint32_t to = 0xFF0000u;
    for (uint32_t i = 0; i < 128u; i++) to = sor1_fill128(to, 0u);
    sor1_dev_write(VDP_CTRL, sor1_be16(sor1_data(0x0199B6u + stage, 2u)), 2u);
    uint32_t list = 0x05F5B8u + (uint32_t)(int32_t)(int16_t)sor1_be16(sor1_data(0x05F5B8u + stage, 2u));
    for (uint32_t i = 0; i < 2u; i++, list += 8u) {
        sor1_dev_write(VDP_CTRL, sor1_be32(sor1_data(list, 4u)), 4u);
        sor1_kosinski(sor1_be32(sor1_data(list + 4u, 4u)), 0xFF8000u);
        uint32_t tiles = 0xFF8000u;
        for (uint32_t j = 0; j < 151u; j++) tiles = sor1_tile_send4(tiles);
    }
    sor1_enigma(sor1_be32(sor1_data(list, 4u)), 0xFF4000u, 0u);
    sor1_enigma(sor1_be32(sor1_data(list + 4u, 4u)), 0xFF4800u, 0u);
    sor1_kosinski(sor1_be32(sor1_data(list + 8u, 4u)), 0xFFA000u);
    sor1_palette_full(sor1_be32(sor1_data(list + 12u, 4u)));
    sor1_w32(0xFFE032u, 0xFF4000u);
    sor1_w32(0xFFE132u, 0xFF4800u);
    list = sor1_plane_start(0xFFE000u, list + 16u, 0xFF0000u);
    (void)sor1_plane_start(0xFFE100u, list, 0xFF2000u);
    sor1_ground_start();
    sor1_plane_draw(0xFFE000u, 0xFF0000u, 0xFFEA00u);
    sor1_plane_draw(0xFFE100u, 0xFF2000u, 0xFFEB20u);
}
