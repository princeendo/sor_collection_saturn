/*
 * $007E54 sor1_drop_held: the container A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD941 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 05 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 0A --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 02 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 02 --set8 FFCD00 01 --set8 FFCD80 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 02 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 01 --set8 FFCC80 01 --set8 FFCC00 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD941 02 --set8 FFCD00 01 --set8 FFCD80 01 --set8 FFCE00 01 --set8 FFCE80 01 --set8 FFCF00 01 --set8 FFCF80 01 --set8 FFD000 01 --set8 FFD080 00 --setreg A0 FFFFD900
 * @mutant s/if (held == 0u) return;//
 * @mutant s/object + 0x41u, 0u/object + 0x41u, 1u/
 * @mutant s/if (!sor1_free_cd00(\&made) \&\& /if (/
 * @mutant s/ \&\& !sor1_free_d080(\&made)//
 * @mutant s/0x007E85u + held/0x007E84u + held/
 * @mutant s/sor1_place_copy(object, made);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_drop_held(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007E54u, call, "sor1_drop_held", 0u)
