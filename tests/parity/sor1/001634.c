/*
 * $001634 sor1_select_start: no arguments, no result. The Nemesis code table is left out (D-141).
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF18 01 --set8 FF8000 11 --set8 FF8001 22 --set8 FFB930 55 --set8 FFFC90 55
 * @sweep FFFF00 0 0 --set8 FFFF18 02 --set8 FF8000 11 --set8 FF8001 22 --set8 FFB930 55 --set8 FFFC90 55
 * @sweep FFFF00 0 0 --set8 FFFF18 03 --set8 FF8000 11 --set8 FF8001 22 --set8 FFB930 55 --set8 FFFC90 55
 * @mutant /sor1_select_start(/,/^}/s/0xFF0000u; at/0xFF0080u; at/
 * @mutant /sor1_select_start(/,/^}/s/0xFFFD00u; at/0xFFFC80u; at/
 * @mutant /sor1_select_start(/,/^}/s/0x012Cu/0x012Du/
 * @mutant /sor1_select_start(/,/^}/s/0xFFFF06u, 1u/0xFFFF06u, 2u/
 * @mutant /sor1_select_start(/,/^}/s/0x0040u/0x0041u/
 * @mutant /sor1_select_start(/,/^}/s/0x071F30u/0x071F32u/
 * @mutant /sor1_select_start(/,/^}/s/0xFFB800u, 6u/0xFFB800u, 7u/
 * @mutant /sor1_select_start(/,/^}/s/0x0020u/0x0021u/
 * @mutant /sor1_select_start(/,/^}/s/== 3u/== 2u/
 * @mutant /sor1_select_start(/,/^}/s/0xFFB880u, 6u/0xFFB880u, 7u/
 * @mutant /sor1_select_start(/,/^}/s/0xFFB8D8u, 2u/0xFFB8D8u, 1u/
 * @mutant /sor1_select_start(/,/^}/s/0x00E0u/0x00E1u/
 * @mutant /sor1_select_start(/,/^}/s/both ? 0x001706u : 0x001708u/both ? 0x001708u : 0x001706u/
 * @mutant /sor1_select_start(/,/^}/s/i < 3u/i < 2u/
 * @mutant /sor1_select_start(/,/^}/s/0x80u, 7u/0x80u, 6u/
 * @mutant /sor1_select_start(/,/^}/s/i == 0u ? 1u/i == 0u ? 0u/
 * @mutant /sor1_select_start(/,/^}/s/i == 1u ? 0u : 2u/i == 1u ? 1u : 2u/
 * @mutant /sor1_select_start(/,/^}/s/i == 1u ? 0u : 2u/i == 1u ? 0u : 1u/
 * @mutant /sor1_select_start(/,/^}/s/0x00352003u/0x00352002u/
 * @mutant /sor1_select_start(/,/^}/s/    sor1_kosinski(0x071C6Cu, 0xFF8000u);//
 * @mutant /sor1_select_start(/,/^}/s/sor1_tilemaps(4u)/sor1_tilemaps(3u)/
 * @mutant /sor1_select_start(/,/^}/s/0x14131211u/0x14131210u/
 * @mutant /sor1_select_start(/,/^}/s/0x00001615u/0x00001614u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_select_start();
    return true;
}

SOR1_PARITY_ENTRY(0x001634u, call, "sor1_select_start", 0u)
