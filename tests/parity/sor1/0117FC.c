/*
 * $0117FC sor1_boss_bars: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 01 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 00 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 00 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 02 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 09 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 55 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 55 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 00 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 00 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 00 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 BF --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA05 40 --set8 FFFA73 02 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 01 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFA05 40 --set8 FFFA73 00 --set8 FFFA74 11 --set8 FFF500 00 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E
 * @sweep FFFF00 0 0 --set8 FFF50E 00 --set8 FFF50F 03 --set8 FFFA77 00 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFFA05 40 --set8 FFF502 D9 --set8 FFF503 00 --set8 FFF508 D9 --set8 FFF509 80 --set8 FFD900 57 --set8 FFD932 00 --set8 FFD933 09 --set8 FFD980 57 --set8 FFD9B2 00 --set8 FFD9B3 0E --set8 FFF54A 11 --set8 FFF54B 22 --set8 FFF54C 33 --set8 FFF54D 44
 * @mutant s/0xFFFA77u) == 0u) {/0xFFFA77u) != 0u) {/
 * @mutant s/stage == 7u || //
 * @mutant s/ || (sor1_r8(0xFFFA05u) \& 0x40u) == 0u/ || false/
 * @mutant s/stage == 6u) {/stage == 5u) {/
 * @mutant s/0xFFFA73u) == 0u) {/0xFFFA73u) != 0u) {/
 * @mutant s/0xFFFA73u, 1u/0xFFFA73u, 2u/
 * @mutant s/0xFFFA74u, 0x50u/0xFFFA74u, 0x51u/
 * @mutant s/if (number == 0u) return;/(void)0;/
 * @mutant s/0xFFF500u, 1u/0xFFF500u, 2u/
 * @mutant s/number \* 2u, 2u/number * 2u + 2u, 2u/
 * @mutant s/entry\[0\] != 0u/entry[0] == 0u/
 * @mutant s/0xFFF508u, 0xFFF54Eu/0xFFF508u, 0xFFF54Cu/
 * @mutant s/0x011906u/0x011908u/
 * @mutant s/0xFFF502u, 0xFFF51Au/0xFFF508u, 0xFFF51Au/
 * @mutant s/0x0118DCu/0x0118DEu/
 * @mutant s/0x01197Eu, 0xFFF53Au/0x01197Eu, 0xFFF53Cu/
 * @mutant s/0xFFF54Au, sor1/0xFFF54Cu, sor1/
 * @mutant s/^    sor1_w32(0xFFF54Au, .*$//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_boss_bars();
    return true;
}

SOR1_PARITY_ENTRY(0x0117FCu, call, "sor1_boss_bars", 0u)
