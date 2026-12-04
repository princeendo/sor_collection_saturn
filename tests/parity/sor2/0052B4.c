/*
 * $0052B4 sor2_find_grab: $0052B4: the object in A2. Returns the object
 * grabbed, compared with the reference's A3 (which is $FFFFF700, past
 * the last object, when none is found).
 *
 * @every 27
 * @sweep 2 -96 96
 * @sweep 24 -64 64
 * @sweep 2 -32768 32752 --step 16 --set8 FFF149 80 --set8 FFF150 00 --set8 FFF151 00 --set8 FFF15E 00 --set8 FFF15F 00 --poke 6A 200 --max 64
 * @sweep 2 -32768 32752 --step 16 --set8 FFF149 80 --set8 FFF150 00 --set8 FFF151 00 --set8 FFF15E 00 --set8 FFF15F 00 --poke 6A 200 --or8 0F 01 --max 64
 * @sweep 2 -32768 32752 --step 64 --set8 FFF149 80 --set8 FFF150 00 --set8 FFF151 00 --set8 FFF15E 00 --set8 FFF15F 00 --poke 6A 200 --or8 FFF149 10 --max 32
 * @sweep 2 -32768 32752 --step 64 --set8 FFF149 80 --set8 FFF150 00 --set8 FFF151 00 --set8 FFF15E 00 --set8 FFF15F 00 --poke 6A 200 --set8 FFF15F 01 --max 32
 * @mutant s/(flags \& 0x30u) != 0u/(flags \& 0x20u) != 0u/
 * @mutant s/if ((sor2_r8(self + OBJ_FACING) \& 0x01u) == 0u) o49 |= 0x01u;//
 * @mutant s/sor2_w32(self + OBJ_HELD_BY, 0u);//
 * @mutant s/if (other == self ||/if (/
 * @mutant s/(uint16_t)(half + half)/half/
 * @mutant s/GRAB_COUNT = 8u/GRAB_COUNT = 7u/
 * @mutant s/|| sor2_r16(other + OBJ_HEIGHT) != 0u//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint32_t grabbed = sor2_find_grab(in->a[2]);
    return ref->end.a[3] == 0xFFFFF700u ? grabbed == 0u : grabbed == ref->end.a[3];
}

SOR2_PARITY_ENTRY(0x0052B4u, call, "sor2_find_grab", 2u)
