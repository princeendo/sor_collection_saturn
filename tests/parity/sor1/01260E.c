/*
 * $01260E sor1_scores_screen: no argument, no result.
 *
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFFF4A 80 --set8 FFFF4B 01 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 08 --set8 FFFF50 00 --set8 FFFF51 10 --set8 FFFF52 11 --set8 FFFF53 12 --set8 FFFF54 00 --set8 FFFF55 02 --set8 FFFF56 40 --set8 FFFF57 99 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 10 --set8 FFFF5C 00 --set8 FFFF5D 13 --set8 FFFF5E 14 --set8 FFFF5F 15 --set8 FFFF60 00 --set8 FFFF61 04 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34
 * @sweep FFFF00 0 0 --set8 FFFF4A 80 --set8 FFFF4B 99 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 08 --set8 FFFF50 00 --set8 FFFF51 1B --set8 FFFF52 1B --set8 FFFF53 1B --set8 FFFF54 00 --set8 FFFF55 07 --set8 FFFF56 40 --set8 FFFF57 98 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 10 --set8 FFFF5C 00 --set8 FFFF5D 10 --set8 FFFF5E 1B --set8 FFFF5F 1B --set8 FFFF60 00 --set8 FFFF61 00 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34
 * @sweep FFFF00 0 0 --set8 FFFF4A C0 --set8 FFFF4B 99 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F FF --set8 FFFF50 00 --set8 FFFF51 10 --set8 FFFF52 11 --set8 FFFF53 1B --set8 FFFF54 00 --set8 FFFF55 03 --set8 FFFF56 00 --set8 FFFF57 98 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 08 --set8 FFFF5C 00 --set8 FFFF5D 10 --set8 FFFF5E 11 --set8 FFFF5F 12 --set8 FFFF60 00 --set8 FFFF61 05 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34
 * @sweep FFFF00 0 0 --set8 FFFF4A 3F --set8 FFFF4B 05 --set8 FFFF4C 00 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 08 --set8 FFFF50 00 --set8 FFFF51 1B --set8 FFFF52 11 --set8 FFFF53 1B --set8 FFFF54 00 --set8 FFFF55 01 --set8 FFFF56 BF --set8 FFFF57 04 --set8 FFFF58 00 --set8 FFFF59 00 --set8 FFFF5A 00 --set8 FFFF5B 08 --set8 FFFF5C 00 --set8 FFFF5D 10 --set8 FFFF5E 11 --set8 FFFF5F 1B --set8 FFFF60 00 --set8 FFFF61 02 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34
 * @sweep FFFF00 0 0 --set8 FFFF4A 7F --set8 FFFF4B 00 --set8 FFFF4C 05 --set8 FFFF4D 00 --set8 FFFF4E 00 --set8 FFFF4F 12 --set8 FFFF50 00 --set8 FFFF51 10 --set8 FFFF52 11 --set8 FFFF53 12 --set8 FFFF54 00 --set8 FFFF55 04 --set8 FFFF46 81 --set8 FFFF47 74 --set8 FFFF48 81 --set8 FFFF49 34
 * @mutant /^static bool mark_take(/,/^}/s/before \& (uint8_t)~bit/before/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0xFFFF48u/0xFFFF46u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/^    sor1_vdp_clear();$//
 * @mutant /^void sor1_scores_screen(/,/^}/s/0xFFFF06u, 0u/0xFFFF06u, 1u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0xFFE000u, 3u/0xFFE000u, 4u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x012922u/0x012924u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/unpack(2u)/unpack(3u)/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x00030201u/0x00030101u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x0258u/0x0259u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/^    sor1_scores_sort();$//
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x8Du/0x8Eu/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0xFFFF46u/0xFFFF48u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x43940003u/0x43960003u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0xFFFFC2u/0xFFFFB6u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x01000000u/0x01020000u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/(marks \& 0x80u) != 0u/(marks \& 0x40u) != 0u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x2000u : (marks/0x6000u : (marks/
 * @mutant /^void sor1_scores_screen(/,/^}/s/marks \& 0x40u/marks \& 0x20u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/line + 1u/line + 2u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/command, 2u, colour + 0x1Bu/command, 1u, colour + 0x1Bu/
 * @mutant /^void sor1_scores_screen(/,/^}/s/command, 2u, colour + 0x1Bu/command, 2u, colour + 0x1Cu/
 * @mutant /^void sor1_scores_screen(/,/^}/s/line + 5u/line + 4u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x00120000u/0x00140000u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0u, colour + 0x1Bu/1u, colour + 0x1Bu/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0u, colour + 0x1Bu/0u, colour + 0x1Au/
 * @mutant /^void sor1_scores_screen(/,/^}/s/take(line, 0x80u)/take(line, 0x20u)/
 * @mutant /^void sor1_scores_screen(/,/^}/s/take(line, 0x40u)/take(line, 0x20u)/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x2000u : mark/0x6000u : mark/
 * @mutant /^void sor1_scores_screen(/,/^}/s/i = 7u/i = 8u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/i < 10u/i < 9u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/!= 0x1Bu) continue/!= 0x1Cu) continue/
 * @mutant /^void sor1_scores_screen(/,/^}/s/line + i, 0u/line + i, 1u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/^            break;$//
 * @mutant /^void sor1_scores_screen(/,/^}/s/line + 7u/line + 8u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x001E0000u/0x00200000u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/colour, 2u/colour, 1u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/line + 10u) \* 7u/line + 10u) * 6u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x012714u/0x012715u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/0x002C0000u/0x002E0000u/
 * @mutant /^void sor1_scores_screen(/,/^}/s/colour, 6u/colour, 5u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_scores_screen();
    return true;
}

SOR1_PARITY_ENTRY(0x01260Eu, call, "sor1_scores_screen", 0u)
