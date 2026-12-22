/*
 * $007E92 sor1_free_d080: no argument; the object A6, Z set when there is one. No route or sweep fills all 48, so its end has no mutant.
 *
 * @sweep FFFF00 0 0 --set8 FFD080 01
 * @sweep FFFF00 0 0 --set8 FFD080 01 --set8 FFD000 01 --set8 FFCF80 01 --set8 FFCF00 01 --set8 FFCE80 01 --set8 FFCE00 01 --set8 FFCD80 01 --set8 FFCD00 01 --set8 FFCC80 01 --set8 FFCC00 01 --set8 FFCB80 01 --set8 FFCB00 01 --set8 FFCA80 01 --set8 FFCA00 01 --set8 FFC980 01 --set8 FFC900 01 --set8 FFC880 01 --set8 FFC800 01 --set8 FFC780 01 --set8 FFC700 01 --set8 FFC680 01 --set8 FFC600 01 --set8 FFC580 01 --set8 FFC500 01 --set8 FFC480 01 --set8 FFC400 01 --set8 FFC380 01 --set8 FFC300 01 --set8 FFC280 01 --set8 FFC200 01
 * @sweep FFFF00 0 0 --set8 FFD080 01 --set8 FFD000 01 --set8 FFCF80 01 --set8 FFCF00 01 --set8 FFCE80 01 --set8 FFCE00 01 --set8 FFCD80 01 --set8 FFCD00 01 --set8 FFCC80 01 --set8 FFCC00 01 --set8 FFCB80 01 --set8 FFCB00 01 --set8 FFCA80 01 --set8 FFCA00 01 --set8 FFC980 01 --set8 FFC900 01 --set8 FFC880 01 --set8 FFC800 01 --set8 FFC780 01 --set8 FFC700 01 --set8 FFC680 01 --set8 FFC600 01 --set8 FFC580 01 --set8 FFC500 01 --set8 FFC480 01 --set8 FFC400 01 --set8 FFC380 01 --set8 FFC300 01 --set8 FFC280 01 --set8 FFC200 01 --set8 FFC180 01 --set8 FFC100 00
 * @mutant s/object = 0xFFD080u/object = 0xFFD000u/
 * @mutant s/object -= 0x80u/object -= 0x100u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    uint32_t object;
    (void)in;
    const bool found = sor1_free_d080(&object);
    return found == ((ref->end.sr & 4u) != 0u) && object == (ref->end.a[6] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x007E92u, call, "sor1_free_d080", 0u)
