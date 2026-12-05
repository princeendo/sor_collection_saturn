/*
 * $00F736 sor2_find_ride: self in A2. Its callers read C and, when set, A3; compared.
 *
 * @every 1
 * @join-every 1
 * @sweep FFF702 -4 4 --set8 FFF732 80 --set8 FFF749 80 --set8 24 01 --set8 25 00 --set8 6A 00 --set8 6B 08 --set8 FFF724 01 --set8 FFF725 00 --set8 FFF76A 00 --set8 FFF76B 08 --set8 02 01 --set8 03 00 --set8 66 00 --set8 67 01 --set8 FFF702 01 --set8 FFF703 00 --set8 FFF766 00 --set8 FFF767 01 --set8 FFF70C 00 --set8 FFF70D 10
 * @sweep FFF70C -2 2 --set8 FFF732 80 --set8 FFF749 80 --set8 24 01 --set8 25 00 --set8 6A 00 --set8 6B 08 --set8 FFF724 01 --set8 FFF725 00 --set8 FFF76A 00 --set8 FFF76B 08 --set8 02 01 --set8 03 00 --set8 66 00 --set8 67 01 --set8 FFF702 01 --set8 FFF703 00 --set8 FFF766 00 --set8 FFF767 01 --set8 FFF70C 00 --set8 FFF70D 8C
 * @mutant s/>= 0x8Cu) continue;/>= 0x8Bu) continue;/
 * @mutant s/if ((int16_t)d < 0) continue;/if ((int16_t)d < 1) continue;/
 * @mutant s/(int16_t)(uint16_t)(d - limit) >= 0/(int16_t)(uint16_t)(d - limit) > 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_slot_t r = sor2_find_ride(in->a[2]);
    if (r.found != ((ref->end.sr & 1u) != 0u)) return false;
    return !r.found || r.obj == ref->end.a[3];
}

SOR2_PARITY_ENTRY(0x00F736u, call, "sor2_find_ride", 2u)
