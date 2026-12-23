/*
 * $012888 sor1_number_send: the digits A6, the VDP command D7, the count less one D6, the first cell D5; the digits after.
 *
 * @sweep FFFF00 0 0 --set8 FFD900 FF --set8 FFD901 98 --set8 FFD902 76 --setreg A6 FFFFD900 --setreg D6 2 --setreg D5 401B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 FF --setreg A6 FFFFD900 --setreg D6 0 --setreg D5 201B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 05 --set8 FFD901 12 --set8 FFD902 FF --setreg A6 FFFFD900 --setreg D6 2 --setreg D5 201B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 FE --set8 FFD901 34 --setreg A6 FFFFD900 --setreg D6 1 --setreg D5 1B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 0F --set8 FFD901 34 --setreg A6 FFFFD900 --setreg D6 1 --setreg D5 1B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 10 --set8 FFD901 34 --setreg A6 FFFFD900 --setreg D6 1 --setreg D5 1B --setreg D7 43940003
 * @sweep FFFF00 0 0 --set8 FFD900 00 --set8 FFD901 00 --setreg A6 FFFFD900 --setreg D6 0 --setreg D5 1B --setreg D7 43940003
 * @mutant s/value != 0xFFu \&\& value/value/
 * @mutant s/value >= 0x10u/value > 0x10u/
 * @mutant s/0x20000u/0x40000u/
 * @mutant s/0x6000u) + 5u/0x6000u) + 6u/
 * @mutant s/first \& 0x6000u/first \& 0x2000u/
 * @mutant s/first + (pair >> 4)/first + (value >> 4)/
 * @mutant s/first + (pair \& 15u)/first + (pair \& 7u)/
 * @mutant s/first + (value \& 15u)/first + (value \& 7u)/
 * @mutant s/(; last != 0u/(; last > 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return (sor1_number_send(in->a[6], in->d[7], in->d[6] & 0xFFFFu, (uint16_t)in->d[5]) & 0xFFFFFFu) == (ref->end.a[6] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x012888u, call, "sor1_number_send", 0u)
