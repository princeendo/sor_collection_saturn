/*
 * $00B132 sor1_companion: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 01 --set8 FFB901 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 01 --set8 FFB901 10 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 01 --set8 FFB901 20 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 01 --set8 FFB901 40 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 00 --set8 FFB901 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFB900 01 --set8 FFB901 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFD100 01 --set8 FFD101 00 --setreg A0 FFFFD100
 * @sweep FFFF00 0 0 --set8 FFC900 00 --set8 FFC901 00 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFD080 01 --set8 FFD081 00 --setreg A0 FFFFD080
 * @sweep FFFF00 0 0 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --set8 FFFF00 00 --set8 FFFF01 16 --set8 FFB900 01 --set8 FFB901 00 --setreg A0 FFFFB900
 * @mutant s/>= 0xD100u/> 0xD100u/
 * @mutant s/>= 0xD100u/>= 0xD080u/
 * @mutant s/sor1_r8(object) == 0u ||/false ||/
 * @mutant s/!= 0x16u/< 0x14u/
 * @mutant s/flags \& 0x60u/flags \& 0x40u/
 * @mutant s/flags \& 0x60u/flags \& 0x20u/
 * @mutant s/|| !sor1_free_c900(\&made)/|| (sor1_free_c900(\&made), false)/
 * @mutant s/flags | 0x20u/flags/
 * @mutant s/0x3Eu, (/0x3Cu, (/
 * @mutant s/0x4Au/0x4Bu/
 * @mutant s/flags \& 0x10u/flags \& 0x00u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_companion(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B132u, call, "sor1_companion", 0u)
