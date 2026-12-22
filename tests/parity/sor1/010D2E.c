/*
 * $010D2E sor1_pause: Z clear while held.
 *
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 02 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 00 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 00 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 80 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 80 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 03 --set8 FFFF2A 01 --set8 FFFA46 03 --set8 FFFA47 00 --set8 FFFA48 00 --set8 FFFC05 00 --set8 FFFC09 00 --set8 FFFA71 00
 * @sweep FFFF00 0 0 --set8 FFF002 00 --set8 FFFF18 01 --set8 FFFF2A 01 --set8 FFFC05 80 --set8 FFFA71 01 --set8 FFFA46 00
 * @sweep FFFF00 0 0 --set8 FFF002 01 --set8 FFFC05 80 --set8 FFFA46 03
 * @sweep FFFF00 0 0 --set8 FFF002 01 --set8 FFFC05 80 --set8 FFFA46 00
 * @mutant s/? 0u : 3u/? 0u : 1u/
 * @mutant s/!start \&\& (playing/(playing/
 * @mutant s/0xFFFA71u) != 0u) return true/0xFFFA71u) != 0u) return false/
 * @mutant s/| 0x80u);/| 0x40u);/
 * @mutant s/0xFFF002u) == 0u/0xFFF002u) <= 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return sor1_pause() == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x010D2Eu, call, "sor1_pause", 0u)
