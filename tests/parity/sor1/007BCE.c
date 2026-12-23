/*
 * $007BCE sor1_touch_mark: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFD93A 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 00 --set8 FFB819 00 --set8 FFD93A 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 01 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB864 00 --set8 FFB865 F0 --set8 FFB866 01 --set8 FFB867 10 --set8 FFB868 00 --set8 FFB869 20 --set8 FFB86A 00 --set8 FFB86B 40 --set8 FFB86C FF --set8 FFB86D F0 --set8 FFB86E 00 --set8 FFB86F 10 --set8 FFB834 01 --set8 FFD93A 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 01 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 00 --set8 FFB871 F0 --set8 FFB872 01 --set8 FFB873 10 --set8 FFB874 00 --set8 FFB875 20 --set8 FFB876 00 --set8 FFB877 40 --set8 FFB878 FF --set8 FFB879 F0 --set8 FFB87A 00 --set8 FFB87B 10 --set8 FFB87C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 02 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 00 --set8 FFB903 01 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 00 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 30 --set8 FFD918 00 --set8 FFD919 00 --set8 FFD902 01 --set8 FFD903 00 --set8 FFD928 01 --set8 FFD929 00 --set8 FFFB22 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 00 --set8 FFB871 F0 --set8 FFB872 01 --set8 FFB873 10 --set8 FFB874 00 --set8 FFB875 20 --set8 FFB876 00 --set8 FFB877 40 --set8 FFB878 FF --set8 FFB879 F0 --set8 FFB87A 00 --set8 FFB87B 10 --set8 FFB87C 00 --set8 FFB87D 00 --setreg A0 FFFFD900
 * @mutant s/if (touch == 3u) touch_forget(object);$/;/
 * @mutant s/other + 0x7Eu, 0u/other + 0x7Eu, 1u/
 * @mutant s/other + 0x7Cu, 0u/other + 0x7Cu, 1u/
 * @mutant s/if (touch == 1u) sor1_w8/if (touch == 5u) sor1_w8/
 * @mutant s/0x7Du, 1u);/0x7Du, 2u);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_touch_mark(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x007BCEu, call, "sor1_touch_mark", 0u)
