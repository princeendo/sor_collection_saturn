/*
 * $007EEA sor1_free_cd00: no argument; the object A6, and Z set when one is free.
 *
 * @sweep FFFF00 0 0 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01
 * @sweep FFFF00 0 0 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 00
 * @sweep FFFF00 0 0 --set8 FFCD00 00
 * @mutant s/object < 0xFFD100u/object < 0xFFD080u/
 * @mutant s/object = 0xFFCD00u/object = 0xFFCD80u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    uint32_t object;
    const bool found = sor1_free_cd00(&object);
    return (object & 0xFFFFFFu) == (ref->end.a[6] & 0xFFFFFFu) && found == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x007EEAu, call, "sor1_free_cd00", 0u)
