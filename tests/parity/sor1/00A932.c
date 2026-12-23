/*
 * $00A932 sor1_touch_other: the object A0. Zero and the sign of D7.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 03 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 00 --set8 FFFF18 03 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8E8 00 --set8 FFB8E9 20 --set8 FFB8EA 00 --set8 FFB8EB 40 --set8 FFB8EC FF --set8 FFB8ED F0 --set8 FFB8EE 00 --set8 FFB8EF 10 --set8 FFB8B4 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 03 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 07 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 03 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 03 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFD93E B8 --set8 FFD93F 80 --set8 FFFF18 03 --set8 FFB864 01 --set8 FFB865 20 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFD990 01 --set8 FFD991 04 --set8 FFD994 00 --set8 FFD995 30 --set8 FFD998 00 --set8 FFD999 00 --set8 FFD982 02 --set8 FFD983 00 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 D9 --set8 FFFB27 80 --setreg A0 FFFFD900
 * @mutant s/touch == 0u) {/touch != 0u) {/
 * @mutant s/u) != 3u/u) == 3u/
 * @mutant s/u) == 0x/u) != 0x/
 * @mutant s/x64u) == 0u ||/x64u) != 0u ||/
 * @mutant s/0u || bo/0u \&\& bo/
 * @mutant s/ body == 0u ||/ body != 0u ||/
 * @mutant s/ body == 0u || !sor1_box_m/ body == 0u \&\& !sor1_box_m/
 * @mutant s/x34u) != 0u ? /x34u) == 0u ? /
 * @mutant s/ch == 0u) {/ch == 1u) {/
 * @mutant s/!= 3u) r/!= 4u) r/
 * @mutant s/ 3u) return 0u;/ 3u) return 1u;/
 * @mutant s/== 0xB800u ? /== 0xB801u ? /
 * @mutant s/u) == 0u || bo/u) == 1u || bo/
 * @mutant s/ body == 0u || !sor1/ body == 1u || !sor1/
 * @mutant s/dy)) return 0u;/dy)) return 1u;/
 * @mutant s/u) != 0u ? 2u /u) != 1u ? 2u /
 * @mutant s/ 0u ? 2u : 0u;/ 0u ? 3u : 0u;/
 * @mutant s/ 2u : 0u;/ 2u : 1u;/
 * @mutant s/_t body = sor1_r8(object + 3u);/_t body = sor1_r8(object - 3u);/
 * @mutant s/_t body = sor1_r8(object + 3u);/_t body = sor1_r8(object + 5u);/
 * @mutant s/r8(0xFFFF18u) !/r8(0xFFFF1Au) !/
 * @mutant s/ + 0x3Eu) =/ + 0x40u) =/
 * @mutant s/ ? 0xFFB880u : / ? 0xFFB882u : /
 * @mutant s/ : 0xFFB800u;/ : 0xFFB802u;/
 * @mutant s/ + 0x64u) =/ + 0x66u) =/
 * @mutant s/ + 0x66u, b/ + 0x68u, b/
 * @mutant s/ + 0x34u) !/ + 0x36u) !/
 * @mutant s/    sor1_w16(other + 0x7Eu, (uint16_t)object);/    sor1_w16(other + 0x80u, (uint16_t)object);/
 * @mutant s/    sor1_w8(other + 0x7Cu, touch);/    sor1_w8(other + 0x7Eu, touch);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    const uint8_t touch = sor1_touch_other(in->a[0]);
    return (touch != 0u) == ((ref->end.sr & 4u) == 0u) && (int8_t)ref->end.d[7] >= 0;
}

SOR1_PARITY_ENTRY(0x00A932u, call, "sor1_touch_other", 0u)
