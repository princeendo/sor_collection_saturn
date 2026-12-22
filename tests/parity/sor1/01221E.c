/*
 * $01221E sor1_text_line: the text A1, the cells A2, their count D6, the first D3, the fill D2; the text A1, the cells A2 after `count`.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 00 --set8 FFD901 FB --set8 FFD902 FC --set8 FFD903 FD --set8 FFD904 41 --set8 FFD905 FE --setreg A1 FFD900 --setreg D6 9
 * @sweep FFFF00 0 0 --set8 FFD900 41 --set8 FFD901 42 --set8 FFD902 43 --set8 FFD903 44 --set8 FFD904 45 --setreg A1 FFD900 --setreg D6 5
 * @sweep FFFF00 0 0 --set8 FFD900 FE --setreg A1 FFD900 --setreg D6 7
 * @sweep FFFF00 0 0 --set8 FFD900 41 --set8 FFD901 42 --set8 FFD902 FE --setreg A1 FFD900 --setreg D6 3
 * @mutant s/== 0xFEu/== 0xFFu/
 * @mutant s/case 0x00u: cell = 0x86D7u/case 0x00u: cell = 0x86D8u/
 * @mutant s/case 0xFBu: cell = 0x87E7u/case 0xFBu: cell = 0x87E8u/
 * @mutant s/case 0xFCu: cell = 0x87EDu/case 0xFCu: cell = 0x87ECu/
 * @mutant s/case 0xFDu: cell = 0x87EEu/case 0xFDu: cell = 0x87EFu/
 * @mutant s/character + first/character/
 * @mutant s/w16(to, fill/w16(to, first/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t count = (uint8_t)in->d[6];
    return (sor1_text_line(in->a[1], in->a[2], count, (uint16_t)in->d[3], (uint16_t)in->d[2]) & 0xFFFFFFu) == (ref->end.a[1] & 0xFFFFFFu) &&
           in->a[2] + count * 2u == ref->end.a[2];
}

SOR1_PARITY_ENTRY(0x01221Eu, call, "sor1_text_line", 0u)
