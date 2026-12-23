/*
 * $001E0E sor1_player_enter: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB859 00 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB859 04 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFB859 00 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFB859 04 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFB859 00 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFB859 04 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFB859 00 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFB859 04 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFB859 00 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFB859 04 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB859 00 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFB859 04 --set8 FFB850 02 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFB859 00 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFB859 04 --set8 FFB850 00 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB859 00 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB859 04 --set8 FFB850 01 --set8 FFB84B 08 --set8 FFB830 00 --set8 FFB801 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84B F7 --set8 FFB801 F6 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFB859 FF --set8 FFFF35 03 --set8 FFB830 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB84B FF --set8 FFB801 F6 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFB859 FF --set8 FFFF35 03 --set8 FFB830 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB8CB 08 --set8 FFB8D9 00 --set8 FFB8B0 00 --set8 FFFF02 00 --set8 FFFF03 02 --set8 FFB8D0 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8CB 08 --set8 FFB8D9 04 --set8 FFB8B0 00 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB8D0 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB8CB 08 --set8 FFB8D9 04 --set8 FFB8B0 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB8D0 00 --setreg A0 FFFFB880
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0xF7u/0xFFu/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/quiet & 8u) == 0u/quiet \& 8u) != 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/    sor1_time_start();//
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/    sor1_flag_start(player);//
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0x4Bu) | 1u/0x4Bu) | 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/1u) | 8u/1u) | 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage \* 10u/stage * 8u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0xFBu/0xFFu/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/flags & 4u/flags \& 8u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/1u) & 0xFEu/1u) \& 0xFFu/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage == 7u ? 0x100u/stage == 7u ? 0x110u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage == 6u ? 0x30u/stage == 5u ? 0x30u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage == 5u ? 0x68u/stage == 4u ? 0x68u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/: 0x40u);/: 0x41u);/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0x18u, 0u/0x18u, 1u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/sor1_be16(place));/sor1_be16(place + 2));/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/place + 2)/place + 4)/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/place + 4)/place + 2)/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0xFFE0u/0xFFE1u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0x001F20u/0x001F24u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage == 7u ? 2u : 0u/stage == 6u ? 2u : 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/first(player) ? 0u : 0x40u/first(player) ? 0x40u : 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/place\[6\]/place[7]/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/| place\[7\]/| place[6]/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/place\[8\]/place[9]/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0x51u, 1u/0x51u, 0u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/    sor1_frame_time(player);//
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0xFFFF21u : 0xFFFF24u/0xFFFF24u : 0xFFFF21u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/stage == 7u ? 0u : (uint8_t)/stage == 6u ? 0u : (uint8_t)/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0xFFFF35u) + 1u/0xFFFF35u) + 2u/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/0x50u);/0x4Fu);/
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/    sor1_panel_counts(player);//
 * @mutant /sor1_player_enter(uint32_t player/,/^}/s/    panel_start(player);//
 * @mutant /void panel_start(/,/^}/s/0x004D30u : 0x004D38u/0x004D38u : 0x004D30u/
 * @mutant /void panel_start(/,/^}/s/0xFF600Au : 0xFF603Eu/0xFF603Eu : 0xFF600Au/
 * @mutant /void panel_start(/,/^}/s/0x1Au/0x1Cu/
 * @mutant /void panel_start(/,/^}/s/row - 0x0Au/row - 0x0Cu/
 * @mutant /void panel_start(/,/^}/s/0x06DC06DDu/0x06DC06DEu/
 * @mutant /void panel_start(/,/^}/s/0x50u/0x52u/
 * @mutant /void panel_start(/,/^}/s/0x06DE06DFu/0x06DE06DEu/
 * @mutant /void panel_start(/,/^}/s/+ 0x25u/+ 0x26u/
 * @mutant /void panel_start(/,/^}/s/0x5Cu/0x5Eu/
 * @mutant /void panel_start(/,/^}/s/0x66u : 0x42u/0x68u : 0x42u/
 * @mutant /void panel_start(/,/^}/s/0x66u : 0x42u/0x66u : 0x44u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_enter(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x001E0Eu, call, "sor1_player_enter", 0u)
