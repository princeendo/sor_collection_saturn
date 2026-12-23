/*
 * $00AA34 sor1_touch_find: the object A0. How in D7, the other one in A1.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFB26 B9 --set8 FFFB27 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 00 --set8 FFFB25 00 --set8 FFFB26 00 --set8 FFFB27 00 --set8 FFFB28 00 --set8 FFFB29 00 --set8 FFFB2A 00 --set8 FFFB2B 00 --set8 FFFB2C B9 --set8 FFFB2D 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 01 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFF18 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 02 --set8 FFFB24 D9 --set8 FFFB25 80 --set8 FFFB26 B9 --set8 FFFB27 00 --set8 FFD982 00 --set8 FFD983 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 D9 --set8 FFFB25 00 --set8 FFFF18 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --set8 FFB87C 00 --set8 FFB859 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB818 00 --set8 FFB819 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 02 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8E8 00 --set8 FFB8E9 20 --set8 FFB8EA 00 --set8 FFB8EB 40 --set8 FFB8EC FF --set8 FFB8ED F0 --set8 FFB8EE 00 --set8 FFB8EF 10 --set8 FFB8B4 00 --set8 FFB8FC 00 --set8 FFB8D9 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB898 00 --set8 FFB899 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --set8 FFB87C 00 --set8 FFB859 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB818 00 --set8 FFB819 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 02 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8E8 00 --set8 FFB8E9 20 --set8 FFB8EA 00 --set8 FFB8EB 40 --set8 FFB8EC FF --set8 FFB8ED F0 --set8 FFB8EE 00 --set8 FFB8EF 10 --set8 FFB8B4 01 --set8 FFB8FC 00 --set8 FFB8D9 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB898 00 --set8 FFB899 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --set8 FFB87C 00 --set8 FFB859 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB818 00 --set8 FFB819 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --set8 FFB87C 00 --set8 FFB859 02 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB818 00 --set8 FFB819 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 02 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8E8 00 --set8 FFB8E9 20 --set8 FFB8EA 00 --set8 FFB8EB 40 --set8 FFB8EC FF --set8 FFB8ED F0 --set8 FFB8EE 00 --set8 FFB8EF 10 --set8 FFB8B4 00 --set8 FFB8FC 00 --set8 FFB8D9 02 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB898 00 --set8 FFB899 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 02 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8E8 00 --set8 FFB8E9 20 --set8 FFB8EA 00 --set8 FFB8EB 40 --set8 FFB8EC FF --set8 FFB8ED F0 --set8 FFB8EE 00 --set8 FFB8EF 10 --set8 FFB8B4 00 --set8 FFB8FC 01 --set8 FFB8D9 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB898 00 --set8 FFB899 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB859 00 --set8 FFB87C 01 --set8 FFB8D9 00 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8FC 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB870 00 --set8 FFB871 00 --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB8D9 00 --set8 FFB8E4 00 --set8 FFB8E5 F0 --set8 FFB8E6 01 --set8 FFB8E7 10 --set8 FFB8FC 00 --set8 FFB8B4 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --set8 FFB87C 00 --set8 FFB859 01 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB818 00 --set8 FFB819 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB864 00 --set8 FFB865 00 --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB870 00 --set8 FFB871 F0 --set8 FFB872 01 --set8 FFB873 10 --set8 FFB874 00 --set8 FFB875 20 --set8 FFB876 00 --set8 FFB877 40 --set8 FFB878 FF --set8 FFB879 F0 --set8 FFB87A 00 --set8 FFB87B 10 --setreg A0 FFFFD900
 * @mutant s/    if (touch != 0u) return touch;/    if (touch == 0u) return touch;/
 * @mutant s/)) == 0u/)) != 0u/
 * @mutant s/0u || (s/0u \&\& (s/
 * @mutant s/& 2u) != 0u) c/\& 2u) == 0u) c/
 * @mutant s/& 1u) != 0u) r/\& 1u) == 0u) r/
 * @mutant s/er != 0u/er == 0u/
 * @mutant s/ft == 0u/ft != 0u/
 * @mutant s/ed == 0u/ed != 0u/
 * @mutant s/wn || li/wn \&\& li/
 * @mutant s/ed != (o/ed == (o/
 * @mutant s/     if (touch != 0u) return tou/     if (touch == 0u) return tou/
 * @mutant s/xFFu) == 0u) b/xFFu) != 0u) b/
 * @mutant s/    if (touch != 0u) return touch;/    if (touch != 1u) return touch;/
 * @mutant s/ \* 0x80u;/ * 0x81u;/
 * @mutant s/)) == 0u || (s/)) == 1u || (s/
 * @mutant s/9u) & 2u) != 0/9u) \& 3u) != 0/
 * @mutant s/ & 1u) !/ \& 2u) !/
 * @mutant s/ != 0u) return 0u;/ != 0u) return 1u;/
 * @mutant s/er != 0u) retu/er != 1u) retu/
 * @mutant s/ft == 0u) retu/ft == 1u) retu/
 * @mutant s/ == 0u) return 0u;/ == 0u) return 1u;/
 * @mutant s/ed == 0u) cont/ed == 1u) cont/
 * @mutant s/     if (touch != 0u) return touch;/     if (touch != 1u) return touch;/
 * @mutant s/eft - 1u);/eft - 2u);/
 * @mutant s/== 0u) b/== 1u) b/
 * @mutant s/FB800u + i \* 0x/FB800u - i * 0x/
 * @mutant s/ = 0xFFB800u + / = 0xFFB802u + /
 * @mutant s/ + 0x59u) &/ + 0x5Bu) \&/
 * @mutant s/ + 0x7Cu) &/ + 0x7Eu) \&/
 * @mutant s/ = 0xFFFB24u; a/ = 0xFFFB26u; a/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    uint32_t other = 0u;
    const uint8_t touch = sor1_touch_find(in->a[0], &other);
    return touch == (uint8_t)ref->end.d[7] && (touch == 0u || (uint16_t)other == (uint16_t)ref->end.a[1]);
}

SOR1_PARITY_ENTRY(0x00AA34u, call, "sor1_touch_find", 0u)
