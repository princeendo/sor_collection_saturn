/*
 * $000FE8 sor1_menu_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFA7B 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFE000 56 --set8 FFE001 78 --set8 FFFB0E 9A --set8 FFFB0F BC --set8 FFB800 11 --set8 FFB87F 22 --set8 FFB880 33 --set8 FFFB0C 45 --set8 FFFB0D 67 --set8 FFFA09 77 --set8 FFFC0A 00
 * @sweep FFFF00 0 0 --set8 FFFA7B 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFE000 56 --set8 FFE001 78 --set8 FFFB0E 9A --set8 FFFB0F BC --set8 FFB800 11 --set8 FFB87F 22 --set8 FFB880 33 --set8 FFFB0C 45 --set8 FFFB0D 67 --set8 FFFA09 77 --set8 FFFC0A 01
 * @sweep FFFF00 0 0 --set8 FFFA7B 55 --set8 FFFF06 12 --set8 FFFF07 34 --set8 FFE000 56 --set8 FFE001 78 --set8 FFFB0E 9A --set8 FFFB0F BC --set8 FFB800 11 --set8 FFB87F 22 --set8 FFB880 33 --set8 FFFB0C 45 --set8 FFFB0D 67 --set8 FFFA09 77 --set8 FFFC0A 80
 * @dead $FFF600 $FFF7FF
 * @mutant s/ne < 3u/ne <= 3u/
 * @mutant s/ne == 1u/ne != 1u/
 * @mutant s/u) != 0u/u) == 0u/
 * @mutant s/A7Bu, 0u);/A7Bu, 1u);/
 * @mutant s/u, 1u);/u, 2u);/
 * @mutant s/u, 3u);/u, 4u);/
 * @mutant s/ck(2u);/ck(3u);/
 * @mutant s/B0Eu, 0u);/B0Eu, 1u);/
 * @mutant s/ = 0x001060u;/ = 0x1061u;/
 * @mutant s/ = 0u; l/ = 1u; l/
 * @mutant s/ < 3u; l/ < 4u; l/
 * @mutant s/== 1u ? /== 2u ? /
 * @mutant s/ ? 0x2000u : / ? 0x2001u : /
 * @mutant s/ : 0u, 9/ : 1u, 9/
 * @mutant s/u, 9u);/u, 10u);/
 * @mutant s/u, 0x40u);/u, 0x41u);/
 * @mutant s/!= 0u;/!= 1u;/
 * @mutant s/ ? 0x072684u : / ? 0x72685u : /
 * @mutant s/ : 0x07267Cu);/ : 0x7267Du);/
 * @mutant s/ ? 1u : / ? 2u : /
 * @mutant s/ : 3u);/ : 4u);/
 * @mutant s/ext + 4u,/ext - 4u,/
 * @mutant s/^    sor1_w8(0xFFFA7Bu, 0u);$//
 * @mutant s/^    sor1_w16(0xFFFF06u, 1u);$//
 * @mutant s/^    sor1_w16(0xFFE000u, 3u);$//
 * @mutant s/^    sor1_tiles_unpack(2u);$//
 * @mutant s/^    sor1_w16(0xFFFB0Eu, 0u);$//
 * @mutant s/^    sor1_object_clear(0xFFB800u);$//
 * @mutant s/^    sor1_w16(0xFFFB0Cu, 0x40u);$//
 * @mutant s/^    sor1_palette_full(other ? 0x072684u : 0x07267Cu);$//
 * @mutant s/^    sor1_w8(0xFFFA09u, other ? 1u : 3u);$//
 * @mutant s/w8(0xFFFA7Bu, 0/w8(0xFFFA7Du, 0/
 * @mutant s/16(0xFFFF06u, 1/16(0xFFFF08u, 1/
 * @mutant s/16(0xFFE000u, 3/16(0xFFE002u, 3/
 * @mutant s/16(0xFFFB0Eu, 0/16(0xFFFB10u, 0/
 * @mutant s/ar(0xFFB800u);/ar(0xFFB802u);/
 * @mutant s/ + 4u, c/ + 6u, c/
 * @mutant s/16(0xFFFB0Cu, 0/16(0xFFFB0Eu, 0/
 * @mutant s/r8(0xFFFC0Au) !/r8(0xFFFC0Cu) !/
 * @mutant s/w8(0xFFFA09u, o/w8(0xFFFA0Bu, o/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_menu_start();
    return true;
}

SOR1_PARITY_ENTRY(0x000FE8u, call, "sor1_menu_start", 0u)
