/*
 * $00502C sor1_player_leave: the player A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB84B 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 00 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB84B 00 --set8 FFB84C 00 --set8 FFB84D 01 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 01 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB890 03 --set8 FFB891 80 --set8 FFB894 00 --set8 FFB895 40 --set8 FFB8CB 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB8A4 00 --set8 FFB8A5 00 --set8 FFB8A6 00 --set8 FFB8A7 00 --set8 FFB8B0 0A --set8 FFB8D4 FF --set8 FFB8D5 FF --set8 FFB8FC 01 --set8 FFB8FD 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB810 03 --set8 FFB811 80 --set8 FFB814 00 --set8 FFB815 4D --set8 FFB84B 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 03 --set8 FFB811 7F --set8 FFB814 00 --set8 FFB815 4B --set8 FFB84B 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 03 --set8 FFB811 7F --set8 FFB814 00 --set8 FFB815 4C --set8 FFB84B 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB890 03 --set8 FFB891 7F --set8 FFB894 00 --set8 FFB895 4F --set8 FFB8CB 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB8A4 00 --set8 FFB8A5 00 --set8 FFB8A6 00 --set8 FFB8A7 00 --set8 FFB8B0 0A --set8 FFB8D4 FF --set8 FFB8D5 FF --set8 FFB8FC 01 --set8 FFB8FD 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB890 03 --set8 FFB891 7F --set8 FFB894 00 --set8 FFB895 50 --set8 FFB8CB 00 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB8A4 00 --set8 FFB8A5 00 --set8 FFB8A6 00 --set8 FFB8A7 00 --set8 FFB8B0 0A --set8 FFB8D4 FF --set8 FFB8D5 FF --set8 FFB8FC 01 --set8 FFB8FD 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 4B --set8 FFB84B 40 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 4D --set8 FFB84B 40 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB84B 20 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB810 04 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFB84B 20 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 01 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB894 00 --set8 FFB895 00 --set8 FFB8CB 60 --set8 FFB8CC 00 --set8 FFB8CD 00 --set8 FFB8A4 00 --set8 FFB8A5 00 --set8 FFB8A6 00 --set8 FFB8A7 00 --set8 FFB8B0 0A --set8 FFB8D4 FF --set8 FFB8D5 FF --set8 FFB8FC 01 --set8 FFB8FD 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 00 --set8 FFFA71 00 --setreg A0 FFFFB880
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 4D --set8 FFB84B 9F --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB824 00 --set8 FFB825 00 --set8 FFB826 00 --set8 FFB827 00 --set8 FFB830 0A --set8 FFB854 FF --set8 FFB855 FF --set8 FFB87C 01 --set8 FFB87D 02 --set8 FFFC04 FF --set8 FFFC05 FF --set8 FFFC08 FF --set8 FFFC09 FF --set8 FFFA73 01 --set8 FFFA74 02 --set8 FFFA71 00 --setreg A0 FFFFB800
 * @mutant s/0xFFFA73u) == 0u) return/0xFFFA73u) == 9u) return/
 * @mutant s/player + 0x7Cu, 0u/player + 0x7Cu, 1u/
 * @mutant s/player + 0x4Cu, 0u/player + 0x4Cu, 1u/
 * @mutant s/player + 0x30u, 3u/player + 0x30u, 2u/
 * @mutant s/0x4Cu) != 0u/0x4Cu) > 1u/
 * @mutant s/0x24u) != 0u) return/0x24u) > 1u) return/
 * @mutant s/reached & 0x20u/reached \& 0x10u/
 * @mutant s/reached & 0x40u/reached \& 0x80u/
 * @mutant s/>= 0x380u/> 0x380u/
 * @mutant s/reached |= 0x40u/reached |= 0x41u/
 * @mutant s/depth < 0x4Cu || depth/depth <= 0x4Cu || depth/
 * @mutant s/depth >= 0x50u/depth > 0x50u/
 * @mutant s/? DOWN : UP/? UP : DOWN/
 * @mutant s/reached | 0x20u/reached | 0x21u/
 * @mutant s/0xFFFA74u, 0x80u/0xFFFA74u, 0x81u/
 * @mutant s/0xFFFA74u) - 1u/0xFFFA74u) - 2u/
 * @mutant s/0xFFFA71u, 1u/0xFFFA71u, 2u/
 * @mutant s/0xFFFB0Cu, 0x40u/0xFFFB0Cu, 0x41u/
 * @mutant s/0xFFFC04u : 0xFFFC08u/0xFFFC08u : 0xFFFC04u/
 * @mutant s/0x54u) & 0x8080u/0x54u) \& 0x80u/
 * @mutant s/sor1_r16(pad) & 0x8080u/sor1_r16(pad) \& 0x80u/
 * @mutant s/LEFT = 0x0404/LEFT = 0x0400/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_player_leave(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00502Cu, call, "sor1_player_leave", 0u)
