/*
 * $008A4C sor1_credits_start: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFE00E 00 --set8 FFE00F 00 --set8 FFE010 00 --set8 FFE011 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFE00E 00 --set8 FFE00F 10 --set8 FFE010 00 --set8 FFE011 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFE00E 01 --set8 FFE00F 08 --set8 FFE010 00 --set8 FFE011 00
 * @sweep FFFF00 0 0 --set8 FFF910 00 --set8 FFF911 10 --set8 FFE00E 00 --set8 FFE00F 00 --set8 FFE010 80 --set8 FFE011 00
 * @mutant s/0x00008AE8u/0x00008AEAu/
 * @mutant s/^    next_step();//
 * @mutant s/^    sor1_palette_load(0x01F98Cu);//
 * @mutant s/^    sor1_credits_roll();//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_credits_start();
    return true;
}

SOR1_PARITY_ENTRY(0x008A4Cu, call, "sor1_credits_start", 0u)
