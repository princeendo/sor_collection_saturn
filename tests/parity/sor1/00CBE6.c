/*
 * $00CBE6 sor1_words_lines: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 01 --set8 FFD967 01 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 09 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 00 --set8 FFD901 F0 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 1B --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 1C --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 1D --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 03 --set8 FFD950 DE --set8 FFD951 12 --set8 FFD952 DF --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 01 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 03 --set8 FFD950 DF --set8 FFD951 12 --set8 FFD952 DE --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 D3 --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 DF --set8 FFD953 12 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD966 00 --set8 FFD967 09 --set8 FFD930 02 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD958 00 --set8 FFD950 D2 --set8 FFD951 12 --set8 FFD952 80 --set8 FFD953 12 --setreg A0 FFFFD900
 * @mutant s/ne >= 28/ne > 28/
 * @mutant s/u) != 0u/u) == 0u/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/ce < 0x/ce <= 0x/
 * @mutant s/        flags_on(object, 1u);/        flags_on(object, 2u);/
 * @mutant s/u, 0xD212u);/u, 0xD213u);/
 * @mutant s/u, 0xD312u);/u, 0xD313u);/
 * @mutant s/        sor1_w16(object + 0x54u, 1u);/        sor1_w16(object + 0x54u, 2u);/
 * @mutant s/        set_state(object, 1u);/        set_state(object, 2u);/
 * @mutant s/>= 28u) {/>= 29u) {/
 * @mutant s/            set_state(object, 2u);/            set_state(object, 3u);/
 * @mutant s/N, 1u) &/N, 2u) \&/
 * @mutant s/ & 0x80u) !/ \& 0x81u) !/
 * @mutant s/!= 0u ? /!= 1u ? /
 * @mutant s/ : 0x03FD8Cu;/ : 0x3FD8Du;/
 * @mutant s/ \* 22u, s/ * 23u, s/
 * @mutant s/50u), 21u, 0u);/50u), 22u, 0u);/
 * @mutant s/x50u), 21u, 0u);/x50u), 21u, 1u);/
 * @mutant s/52u), 21u, 0u);/52u), 22u, 0u);/
 * @mutant s/x52u), 21u, 0u);/x52u), 21u, 1u);/
 * @mutant s/ap(0x03FB0Eu, p/ap(0x3FB0Fu, p/
 * @mutant s/e, 21u, 0/e, 22u, 0/
 * @mutant s/ce, 21u, 0u);/ce, 21u, 1u);/
 * @mutant s/== 0u;/== 1u;/
 * @mutant s/ + 0x100u);/ + 0x101u);/
 * @mutant s/ < 0xE012u ? / < 0xE013u ? /
 * @mutant s/ : 0xC012u);/ : 0xC013u);/
 * @mutant s/ine + 1u)/ine - 1u)/
 * @mutant s/at) - 1u)/at) + 1u)/
 * @mutant s/at) + 0x1/at) - 0x1/
 * @mutant s/^        sor1_w16(object + 0x50u, 0xD212u);$//
 * @mutant s/^        sor1_w16(object + 0x52u, 0xD312u);$//
 * @mutant s/^        sor1_byte_map(0x03FB0Eu, sor1_r16(object + 0x52u), 21u, 0u);$//
 * @mutant s/^        sor1_w8(object + 0x58u, (uint8_t)(line + 1u));$//
 * @mutant s/^        sor1_byte_map(0x03FB0Eu, place, 21u, 0u);$//
 * @mutant s/^        sor1_w16(object + 0x50u, place >> 14); \/\* what is left of the VDP command; not read again \*\/$//
 * @mutant s/^    sor1_w16(at, left);$//
 * @mutant s/    switch (sor1_r8(object + 0x30u)) {/    switch (sor1_r8(object + 0x32u)) {/
 * @mutant s/ + 0x50u, 0/ + 0x52u, 0/
 * @mutant s/ + 0x52u, 0/ + 0x54u, 0/
 * @mutant s/        sor1_w16(object + 0x54u, 1u);/        sor1_w16(object + 0x56u, 1u);/
 * @mutant s/        sor1_w16(object + 0x54u, 0x40u);/        sor1_w16(object + 0x56u, 0x40u);/
 * @mutant s/e = sor1_r8(object + 0x58u);/e = sor1_r8(object + 0x5Au);/
 * @mutant s/ect + 0x50u), 21u/ect + 0x52u), 21u/
 * @mutant s/ect + 0x52u), 21u/ect + 0x54u), 21u/
 * @mutant s/ + 0x58u, (/ + 0x5Au, (/
 * @mutant s/ws(object + 0x50u);/ws(object + 0x52u);/
 * @mutant s/        next_rows(object + 0x52u);/        next_rows(object + 0x54u);/
 * @mutant s/16(object + 0x52u);/16(object + 0x54u);/
 * @mutant s/object + 0x50u, place >/object + 0x52u, place >/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_words_lines(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00CBE6u, call, "sor1_words_lines", 0u)
