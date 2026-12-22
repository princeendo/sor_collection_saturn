/*
 * $00A59C sor1_appear: the object A0; Z clear when shown.
 *
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 01 --set8 FFB911 01 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 00 --set8 FFB911 FF --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 01 --set8 FFB911 40 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 08 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 01 --set8 FFB911 40 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 08 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 02 --set8 FFB911 44 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 02 --set8 FFB911 45 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 80 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFB940 00 --set8 FFB901 00 --set8 FFB910 00 --set8 FFB911 10 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 80 --set8 FFE003 00 --setreg A0 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFFF02 00 --set8 FFFF03 00 --set8 FFB940 80 --set8 FFB901 00 --set8 FFB910 80 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 00 --set8 FFB919 00 --set8 FFE002 01 --set8 FFE003 00 --setreg A0 FFFFB900
 * @mutant s/object + 1u) | 1u/object + 1u) | 0u/
 * @mutant s/    sor1_screen_place(object);/    ;/
 * @mutant s/0x40u) \& 0x80u/0x40u) \& 0x40u/
 * @mutant s/== 7u;/== 6u;/
 * @mutant s/camera >= x/camera > x/
 * @mutant s/0x144u) < (int16_t)x/0x144u) <= (int16_t)x/
 * @mutant s/(int16_t)(uint16_t)(camera + 0x144u) < (int16_t)x/(uint16_t)(camera + 0x144u) < x/
 * @mutant s/\& 0xFEu/\& 0xFFu/
 * @mutant s/\& 0x7Fu/\& 0xFFu/
 * @mutant s/if (!shown) return false/if (!shown) return true/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_appear(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00A59Cu, call, "sor1_appear", 0u)
