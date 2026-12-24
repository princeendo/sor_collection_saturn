/*
 * $0062BA sor1_weapon_lobbed: the object A0. No result. No route runs it: the calls of $005D34, the
 * same state of the other weapons, stand in.
 *
 * @capture-at 005D34
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD97C 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFC900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD97C 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFC900 01 --set8 FFC980 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD97C 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFB22 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 50 --set8 FFD97C 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFB22 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD928 00 --set8 FFD929 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFD97C 00 --set8 FFC900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFD97C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFA010 11 --set8 FFD801 01 --set8 FFD812 00 --set8 FFD813 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 01 --set8 FFD919 00 --set8 FFD97C 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --setreg A0 FFFFD900
 * @mutant s/sor1_touch(object) == 0u \&\& //
 * @mutant s/ \&\& sor1_r8(object + 0x7Cu) == 0u//
 * @mutant s/ \&\& sor1_ground_here(object, \&height) == 0u) {/ \&\& (height = 1u) != 0u) {/
 * @mutant s/0x56u, 1u/0x56u, 2u/
 * @mutant s/made, 0x0Cu/made, 0x0Du/
 * @mutant s/made + 8u, 4u/made + 8u, 6u/
 * @mutant s/made + 0x56u, 4u/made + 0x56u, 5u/
 * @mutant s/^    bits_set(object, HIDDEN);/    ;/
 * @mutant s/^        sor1_place_copy(object, made);/        ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_weapon_lobbed(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0062BAu, call, "sor1_weapon_lobbed", 0u)
