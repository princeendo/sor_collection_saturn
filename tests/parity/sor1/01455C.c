/*
 * $01455C sor1_pair_strength: the enemy A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 00 --set8 FFD940 10 --set8 FFD941 00 --set8 FFD949 20 --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 01 --set8 FFD940 10 --set8 FFD941 01 --set8 FFD949 20 --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 02 --set8 FFD940 01 --set8 FFD941 00 --set8 FFD949 20 --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFD940 0F --set8 FFD941 00 --set8 FFD949 10 --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFD940 02 --set8 FFD941 01 --set8 FFD949 2F --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFFFC6 00 --set8 FFFFC7 03 --set8 FFD940 00 --set8 FFD941 00 --set8 FFD949 30 --set8 FFD932 00 --set8 FFD933 10 --set8 FFF502 00 --set8 FFF503 00 --set8 FFF508 00 --set8 FFF509 00 --set8 FFF50E 00 --set8 FFF50F 00 --setreg A0 FFD900
 * @mutant s/0xFFFFC6u) \* 2u/0xFFFFC6u) * 1u/
 * @mutant s/row\[1\] + (numbered ? 2u/row[1] + (numbered ? 3u/
 * @mutant s/0x40u) \& 0x0Fu/0x40u) \& 0x1Fu/
 * @mutant s/>> 4 == 2u/>> 4 == 1u/
 * @mutant s/0x32u) + 2u/0x32u) + 4u/
 * @mutant s/0x41u) == 0u/0x41u) != 0u/
 * @mutant s/0xFFF50Eu, 6u/0xFFF50Eu, 5u/
 * @mutant s/0xFFF50Eu, 7u/0xFFF50Eu, 5u/
 * @mutant s/0xFFF508u, enemy/0xFFF506u, enemy/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_pair_strength(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x01455Cu, call, "sor1_pair_strength", 0u)
