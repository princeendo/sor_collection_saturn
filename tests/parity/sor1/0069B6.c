/*
 * $0069B6 sor1_state_fall_3: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFA010 00 --set8 FFD800 02 --set8 FFD810 00 --set8 FFD811 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 40 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 55 --set8 FFD927 55 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFA010 00 --set8 FFD800 02 --set8 FFD810 00 --set8 FFD811 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 9F --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 55 --set8 FFD927 55 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFA010 00 --set8 FFD800 02 --set8 FFD810 00 --set8 FFD811 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 A0 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 55 --set8 FFD927 55 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFA010 00 --set8 FFD800 02 --set8 FFD810 00 --set8 FFD811 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 A0 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 55 --set8 FFD927 55 --set8 FFD930 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFA010 00 --set8 FFD800 00 --set8 FFD810 00 --set8 FFD811 A0 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD918 00 --set8 FFD919 A0 --set8 FFD924 00 --set8 FFD925 01 --set8 FFD926 55 --set8 FFD927 55 --set8 FFD930 01 --setreg A0 FFFFD900
 * @mutant s/!= 0u) {$/== 0u) {/
 * @mutant s/0x24u, 3u);/0x24u, 2u);/
 * @mutant s/0x30u) + 1u);/0x30u) + 2u);/
 * @mutant s/^    sor1_move(object);//
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_state_fall_3(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x0069B6u, call, "sor1_state_fall_3", 0u)
