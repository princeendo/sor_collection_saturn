/*
 * $009F96 sor1_step_x: the object A0; bit 0 of D5 set at the end.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD910 15 --set8 FFD911 0F --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD910 15 --set8 FFD911 0E --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFD910 13 --set8 FFD911 FF --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFD910 13 --set8 FFD911 FE --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFD910 02 --set8 FFD911 F1 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFD910 02 --set8 FFD911 F2 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD910 00 --set8 FFD911 01 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD912 00 --set8 FFD913 00 --set8 FFD91C FF --set8 FFD91D FF --set8 FFD91E 00 --set8 FFD91F 00 --setreg A0 FFD900 --setreg D5 0
 * @mutant s/>= (stage/> (stage/
 * @mutant s/<= 0x02F00000/< 0x02F00000/
 * @mutant s/(int32_t)to < 0;/(int32_t)to <= 0;/
 * @mutant s/stage == 7u/stage == 8u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_step_x(in->a[0]) == ((ref->end.d[5] & 1u) != 0u) || (in->d[5] & 1u) != 0u;
}

SOR1_PARITY_ENTRY(0x009F96u, call, "sor1_step_x", 0u)
