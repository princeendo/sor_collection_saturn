/*
 * $00ABA4 sor1_object_touch: the object A0, the other one A1. The kind of hit in D7.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 00 --set8 FFD929 77 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 00 --set8 FFD929 78 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 C7 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 C8 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 00 --set8 FFD929 77 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 00 --set8 FFD929 78 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 C7 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 C8 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 80 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 01 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 01 --set8 FFD903 04 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 12 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 08 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 04 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 12 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 08 --set8 FFB903 00 --setreg A0 FFFFD900 --setreg A1 FFFFB900
 * @mutant s/ow != 0u/ow == 0u/
 * @mutant s/0u && bo/0u || bo/
 * @mutant s/dy != 0u/dy == 0u/
 * @mutant s/dy != 0u && sor1_box/dy != 0u || sor1_box/
 * @mutant s/ow == 0u/ow != 0u/
 * @mutant s/0u || ot/0u \&\& ot/
 * @mutant s/_body == 0u ||/_body != 0u ||/
 * @mutant s/_body == 0u || !sor1_boxes/_body == 0u \&\& !sor1_boxes/
 * @mutant s/ x >= 0x/ x > 0x/
 * @mutant s/8u && x /8u || x /
 * @mutant s/ x < 0x/ x <= 0x/
 * @mutant s/ow != 0u && bo/ow != 1u \&\& bo/
 * @mutant s/dy != 0u && so/dy != 1u \&\& so/
 * @mutant s/ ? 5u : / ? 6u : /
 * @mutant s/ 5u : 0u;/ 5u : 1u;/
 * @mutant s/ow == 0u || ot/ow == 1u || ot/
 * @mutant s/_body == 0u || !sor1/_body == 1u || !sor1/
 * @mutant s/ow)) return 0u;/ow)) return 1u;/
 * @mutant s/ ? 4u : / ? 5u : /
 * @mutant s/ 4u : 0u;/ 4u : 1u;/
 * @mutant s/>= 0x78u &&/>= 0x79u \&\&/
 * @mutant s/ < 0x1C8u;/ < 0x1C9u;/
 * @mutant s/her + 2u)/her - 2u)/
 * @mutant s/), body = sor1_r8(object + 3u);/), body = sor1_r8(object - 3u);/
 * @mutant s/ect + 2u)/ect - 2u)/
 * @mutant s/her + 3u)/her - 3u)/
 * @mutant s/her + 2u), bod/her + 4u), bod/
 * @mutant s/), body = sor1_r8(object + 3u);/), body = sor1_r8(object + 5u);/
 * @mutant s/ect + 2u), oth/ect + 4u), oth/
 * @mutant s/her + 3u);/her + 5u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_object_touch(in->a[0], in->a[1]) == (uint8_t)ref->end.d[7];
}

SOR1_PARITY_ENTRY(0x00ABA4u, call, "sor1_object_touch", 0u)
