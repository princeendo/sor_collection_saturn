/*
 * $00F93C sor1_side_place: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 02 --set8 FFD910 01 --set8 FFD911 A0 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 02 --set8 FFD910 01 --set8 FFD911 A1 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 02 --set8 FFD910 80 --set8 FFD911 00 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 01 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 00 --setreg A0 FFD900
 * @sweep FFFF00 0 0 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD940 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 C0 --set8 FFD943 00 --set8 FFD970 C0 --set8 FFD971 80 --set8 FFD977 05 --set8 FFC014 00 --set8 FFC015 33 --set8 FFC0F7 01 --setreg A0 FFD900
 * @mutant s/== 2u ? 0x60u/== 2u ? 0x61u/
 * @mutant s/!= 0u ? 0x80u : 0xA0u/!= 0u ? 0xA0u : 0x80u/
 * @mutant s/>= (int16_t)sor1_r16(object + 0x10u)/> (int16_t)sor1_r16(object + 0x10u)/
 * @mutant s/left ? 1u : 0u/left ? 0u : 1u/
 * @mutant s/left ? middle - off/!left ? middle - off/
 * @mutant s/0x42u) + 0x14u/0x42u) + 0x10u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_side_place(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00F93Cu, call, "sor1_side_place", 0u)
