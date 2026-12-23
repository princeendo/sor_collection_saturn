/*
 * $00351E sor1_player_hit: the player A0; Z clear when no strength is left.
 *
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 00 --set8 FFB856 00 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 00 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 03 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 00 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 05 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 00 --set8 FFB856 08 --set8 FFB832 00 --set8 FFB833 50 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 05 --set8 FFB856 00 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 05 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 03 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 05 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 05 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 05 --set8 FFB856 08 --set8 FFB832 00 --set8 FFB833 50 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 50 --set8 FFB856 00 --set8 FFB832 00 --set8 FFB833 10 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 50 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 03 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 50 --set8 FFB856 03 --set8 FFB832 00 --set8 FFB833 05 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB87E B9 --set8 FFB87F 00 --set8 FFB934 50 --set8 FFB856 08 --set8 FFB832 00 --set8 FFB833 50 --set8 FFB84B FF --set8 FFB800 01 --setreg A0 FFFFB800
 * @mutant /sor1_player_hit(uint32_t player/,/^}/s/amount != 0u ?/amount == 0u ?/
 * @mutant /sor1_player_hit(uint32_t player/,/^}/s/+ 0x34u/+ 0x33u/
 * @mutant /sor1_player_hit(uint32_t player/,/^}/s/0x56u/0x57u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_player_hit(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00351Eu, call, "sor1_player_hit", 0u)
