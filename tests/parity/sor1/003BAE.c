/*
 * $003BAE sor1_solid_stops: the object A0, the solid A1, X D0, depth D1; Z clear when it stops the object.
 *
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021B --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E4 --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021C --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F6
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021B --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E4 --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021C --setreg D1 01F7
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F6
 * @sweep FFB900 0 0 --set8 FFB900 19 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F1
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021B --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E4 --setreg D1 01F1
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021C --setreg D1 01F1
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 01F0
 * @sweep FFB900 0 0 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E5 --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 01E5
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021D --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E2 --setreg D1 01E5
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021E --setreg D1 01E5
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 01E4
 * @sweep FFB900 0 0 --set8 FFB900 1D --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021D --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E2 --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 021E --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 01EC
 * @sweep FFB900 0 0 --set8 FFB900 1F --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01E3 --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01DD --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 0223 --setreg D1 0203
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01DC --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 0224 --setreg D1 01ED
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01DD --setreg D1 01EC
 * @sweep FFB900 0 0 --set8 FFB900 41 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --setreg A1 FFB900 --setreg D0 01DD --setreg D1 0204
 * @sweep FFB900 0 0 --set8 FFB800 01 --set8 FFB900 45 --set8 FFB91C 01 --setreg A1 FFB900 --setreg A0 FFB800 --setreg D0 0010 --setreg D1 0010
 * @sweep FFB900 0 0 --set8 FFB800 01 --set8 FFB900 18 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --set8 FFB820 00 --set8 FFB821 00 --set8 FFB822 00 --set8 FFB823 00 --setreg A1 FFB900 --setreg A0 FFB800 --setreg D0 0200 --setreg D1 0200
 * @sweep FFB900 0 0 --set8 FFB900 11 --set8 FFB910 02 --set8 FFB911 00 --set8 FFB914 02 --set8 FFB915 00 --set8 FFB91D 03 --set8 FFB920 00 --set8 FFB921 00 --set8 FFB922 00 --set8 FFB923 00 --setreg A0 FFB900 --setreg A1 FFB900 --setreg D0 0200 --setreg D1 0200
 * @mutant s/left >= x/left > x/
 * @mutant s/x >= right/x > right/
 * @mutant s/back >= z/back > z/
 * @mutant s/z >= front/z > front/
 * @mutant s/? (uint16_t)(right - left) : 0u/? 0u : (uint16_t)(right - left)/
 * @mutant s/(at + sor1_be16(size) + side)/(left + side)/
 * @mutant s/== 0x18u ? 1u/== 0x18u ? 2u/
 * @mutant s/== 0x1Fu ? 3u/== 0x1Fu ? 4u/
 * @mutant s/== 0x45u/== 0x44u/
 * @mutant s/== 0x19u ? 0u/== 0x1Au ? 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const bool stops = sor1_solid_stops(in->a[0], in->a[1], (uint16_t)in->d[0], (uint16_t)in->d[1]);
    return stops == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003BAEu, call, "sor1_solid_stops", 0u)
