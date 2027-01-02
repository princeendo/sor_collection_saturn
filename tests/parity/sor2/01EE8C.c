/*
 * $01EE8C sor2_kind48_dropped_state: the object in A2, from the item pass
 * ($010B1E, table $01E674 state $20), which reads no register it leaves;
 * work RAM is compared.
 *
 * Japan only, so no USA route runs it: the captures are state $2C's
 * ($01F340, the same pass and A2), replayed from here. The sweeps: in the
 * air over the ground line (+$5E; Y speed 2), the first touch with one and
 * two ground touches left and with a speed whose quarter rounds, then
 * lying still (+$2A 0) with frames left, at the last and at 0 (wraps).
 *
 * @capture-at 01F340
 * @from 126500
 * @every 1
 * @sweep 5E -4 4 --set8 5E FF --set8 5F FE --set8 60 00 --set8 61 00 --set8 2A 00 --set8 2B 02 --set8 2C 00 --set8 2D 00 --set8 2E 00 --set8 2F 02 --set8 30 00 --set8 31 00 --set8 3A 00 --set8 3B 01 --max 16
 * @sweep 5E -4 4 --set8 5E FF --set8 5F FE --set8 60 00 --set8 61 00 --set8 2A FF --set8 2B FE --set8 2C 00 --set8 2D 00 --set8 2E 00 --set8 2F 02 --set8 30 12 --set8 31 35 --set8 3A 00 --set8 3B 02 --max 16
 * @sweep 3A 0 2 --set8 2A 00 --set8 2B 00 --set8 2C 00 --set8 2D 00 --set8 3A 00 --set8 3B 00 --set8 49 80 --max 16
 * @mutant s/GRAVITY = 0x4000u/GRAVITY = 0x2000u/
 * @mutant s/LIE_FRAMES = 0x1Eu/LIE_FRAMES = 0x1Fu/
 * @mutant s/sor2_w32(self + OBJ_PUSH_X, speed_x);//
 * @mutant s/(height \& 0x80000000u) != 0u/(int32_t)height <= 0/
 * @mutant s/(speed_y + GRAVITY) >> 2/speed_y >> 2/
 * @mutant s/if (touches != 0u)/if (touches > 1u)/
 * @mutant s/ ^ 0x10u/ | 0x10u/
 * @mutant s/if (frames != 0u)/if (frames > 1u)/
 * @mutant s/sor2_w8(self + OBJ_FLAGS_49, 0u);//
 * @mutant s/sor2_w16(self + OBJ_STATE, 0u);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor2_kind48_dropped_state(in->a[2]);
    return true;
}

SOR2_PARITY_ENTRY(0x01EE8Cu, call, "sor2_kind48_dropped_state", 2u)
