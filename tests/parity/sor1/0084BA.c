/*
 * $0084BA sor1_nemesis_start: no argument, no result. The bytes of D-141 are left out.
 *
 * @dead $FFDCD0 $FFDCD3
 * @dead $FFDD10 $FFDD27
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFDD28 00 --set8 FFDD29 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00
 * @sweep FFFF00 0 0 --set8 FFDD28 00 --set8 FFDD29 03
 * @sweep FFFF00 0 0 --set8 FFDD28 00 --set8 FFDD29 00 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 B0 --set8 FFDCD3 46
 * @mutant s/size \/ TILE)/size \/ TILE + 1u)/
 * @mutant s/ || sor1_r16(TILES_LEFT) != 0u//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_nemesis_start();
    return true;
}

SOR1_PARITY_ENTRY(0x0084BAu, call, "sor1_nemesis_start", 0u)
