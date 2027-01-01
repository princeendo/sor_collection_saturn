/*
 * $01EE12 sor2_kind48_drop: the dropper in A2, D0, D1 and D2.W as $01EE56
 * takes them, the state D3.W, the speeds D4 and D5. Its caller ($01EE04)
 * writes through the A0 it leaves, found or not; A0 and C are compared.
 *
 * Japan only, so no USA route runs it: the captures are $01ED60's (the
 * same A2), replayed from here with the registers $01EDE4 sets. The
 * sweeps: facing right and left, and all six item objects taken.
 *
 * @capture-at 01ED60
 * @from 126100
 * @every 1
 * @sweep FFFC22 0 0 --set8 0F 32 --setreg D0 200000 --setreg D1 FFAD0000 --setreg D2 3A --setreg D3 20 --setreg D4 20000 --setreg D5 20000 --max 16
 * @sweep FFFC22 0 0 --set8 0F 33 --setreg D0 200000 --setreg D1 FFAD0000 --setreg D2 3A --setreg D3 20 --setreg D4 30000 --setreg D5 20000 --max 16
 * @sweep FFFC22 0 0 --set8 FFF701 20 --set8 FFF781 20 --set8 FFF801 20 --set8 FFF881 20 --set8 FFF901 20 --set8 FFF981 20 --max 4
 * @sweep FFFC22 0 0 --set8 FFF700 00 --set8 FFF701 00 --set8 FFF740 11 --set8 FFF710 22 --max 4
 * @mutant s/if (!s.found) return s;//
 * @mutant s/OBJ_STATE, state)/OBJ_STATE, 0x22u)/
 * @mutant s/OBJ_SPEED_X, speed_x)/OBJ_SPEED_X, speed_y)/
 * @mutant s/    KIND = 0x30u/    KIND = 0x32u/
 * @mutant s/sor2_r16(self + OBJ_TILES)/0u/
 * @mutant s/OBJ_10, 0xFFFFu)/OBJ_10, 0u)/
 * @mutant s/OBJ_1E, 0x1Cu)/OBJ_1E, 0x0Cu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const sor2_slot_t s = sor2_kind48_drop(in->a[2], in->d[0], in->d[1], (uint16_t)in->d[2], (uint16_t)in->d[3],
                                           in->d[4], in->d[5]);
    return s.obj == ref->end.a[0] && (!s.found || (ref->end.a[0] & 0xFFFFu) < 0xFA00u);
}

SOR2_PARITY_ENTRY(0x01EE12u, call, "sor2_kind48_drop", 2u)
