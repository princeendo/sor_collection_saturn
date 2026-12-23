/*
 * $013A7A sor1_burst_step: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 02 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 07 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 7F --set8 FFFF41 FF --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 55 --set8 FFFF43 55 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 01 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 00 --set8 FFFF43 02 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 01 --set8 FFFF42 00 --set8 FFFF43 07 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 7F --set8 FFFF41 FF --set8 FFFF42 12 --set8 FFFF43 34 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 00 --set8 FFFF41 00 --set8 FFFF42 55 --set8 FFFF43 55 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 08 --set8 FFD909 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 01 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 02 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 03 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 00 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD954 00 --set8 FFD955 04 --set8 FFD909 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD912 11 --set8 FFD913 11 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD916 22 --set8 FFD917 22 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD91A 33 --set8 FFD91B 33 --set8 FFFF40 12 --set8 FFFF41 34 --set8 FFFF42 56 --set8 FFFF43 78 --set8 FFB900 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFB900 01 --set8 FFB980 01 --set8 FFBA00 01 --set8 FFBA80 01 --set8 FFBB00 01 --set8 FFBB80 01 --set8 FFBC00 01 --set8 FFBC80 01 --set8 FFBD00 01 --set8 FFBD80 01 --set8 FFBE00 01 --set8 FFBE80 01 --set8 FFBF00 01 --set8 FFBF80 01 --set8 FFC000 01 --set8 FFC080 01 --set8 FFC100 01 --set8 FFC180 01 --set8 FFC200 01 --set8 FFC280 01 --set8 FFC300 01 --set8 FFC380 01 --set8 FFC400 01 --set8 FFC480 01 --set8 FFC500 01 --set8 FFC580 01 --set8 FFC600 01 --set8 FFC680 01 --set8 FFC700 01 --set8 FFC780 01 --set8 FFC800 01 --set8 FFC880 01
 * @mutant s/(left \& 3u) != 3u/(left \& 3u) != 2u/
 * @mutant s/(left \& 3u) != 3u/(left \& 7u) != 3u/
 * @mutant s/ || !sor1_object_find(1u, 0u, \&made)/ || (sor1_object_find(1u, 0u, \&made), false)/
 * @mutant s/made, 0x37u/made, 0x38u/
 * @mutant s/0x5Au, 1u/0x5Au, 0u/
 * @mutant s/sor1_random() \& 7u/sor1_random() \& 3u/
 * @mutant s/sor1_random() \& 0x1Fu/sor1_random() \& 0x0Fu/
 * @mutant s/\& 0x3Fu) - 0x10u/\& 0x1Fu) - 0x10u/
 * @mutant s/\& 0x3Fu) - 0x10u/\& 0x3Fu) - 0x11u/
 * @mutant s/(object + 9u) \& 2u/(object + 9u) \& 3u/
 * @mutant s/0x59u, 1u/0x59u, 0u/
 * @mutant s/^        aside = (uint16_t)-aside;//
 * @mutant s/sor1_w32(made + i, sor1_r32(object + i))/sor1_w16(made + i, sor1_r16(object + i))/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_burst_step(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x013A7Au, call, "sor1_burst_step", 0u)
