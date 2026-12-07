/*
 * $0137A4 sor2_kind38_held: enemy kind $26 in A2, from its state table
 * (the pass reads nothing it leaves); work RAM is compared. A sweep to
 * the break-free count's end (+$CC = 0) is 26 of 28 reference
 * unsupported (its sound $022E), so that path has no check and no
 * mutant. A sweep holds it one step short (+$CC = 1, both players in
 * state $1A and holding). Two sweeps set
 * both players (the holders) to kind 4 with animation $4E and kind 0
 * with animation $50, the edges of the held animation's choice.
 *
 * @every 1
 * @from 122900
 * @sweep FFFC22 0 0 --or8 48 80 --max 32
 * @sweep FFFC22 0 0 --set8 48 00 --max 32
 * @sweep FFFC22 0 0 --set8 48 00 --set8 CC 01 --set8 FFEF00 00 --set8 FFEF01 1A --set8 FFF000 00 --set8 FFF001 1A --or8 FFEF49 20 --or8 FFF049 20 --max 32
 * @sweep FFFC22 0 0 --or8 48 80 --set8 FFEF0C 00 --set8 FFEF0D 04 --set8 FFEF0E 00 --set8 FFEF0F 4E --set8 FFF00C 00 --set8 FFF00D 04 --set8 FFF00E 00 --set8 FFF00F 4E --max 32
 * @sweep FFFC22 0 0 --or8 48 80 --set8 FFEF0C 00 --set8 FFEF0D 00 --set8 FFEF0E 00 --set8 FFEF0F 50 --set8 FFF00C 00 --set8 FFF00D 00 --set8 FFF00E 00 --set8 FFF00F 50 --max 32
 * @mutant s/kind == 4u \&\& sor2_r16(holder + OBJ_ANIM) >= 0x4Eu/kind == 4u \&\& sor2_r16(holder + OBJ_ANIM) >= 0x4Fu/
 * @mutant s/anim = 0x2Cu;/anim = 0x2Du;/
 * @mutant s/anim = 0x2Au;/anim = 0x2Bu;/
 * @mutant s/OBJ_STATE, 0x10u/OBJ_STATE, 0x12u/
 * @mutant s/!= 0x1Au) return;/!= 0x1Cu) return;/
 * @mutant s/0x20u) == 0u) {/0x10u) == 0u) {/
 * @mutant s/if ((n \& 0x80u) != 0u) break_free(self);/if (n == 0u) break_free(self);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind38_held(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x0137A4u, call, "sor2_kind38_held", 2u)
