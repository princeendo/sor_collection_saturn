/*
 * $00E7B0 sor1_enemy_seizes: the enemy A0; Z clear when its state is new.
 *
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 07 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 08 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 00 --set8 FFB819 F9 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 00 --set8 FFB819 F8 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 81 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 09 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 01 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 80 --set8 FFB84C B9 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 0A --set8 FFB818 01 --set8 FFB819 80 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 5C
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 5D
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 5B
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 01 --set8 000019 00 --set8 000002 01 --set8 000003 00 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 01 --set8 FFB870 80 --set8 FFB871 01 --set8 FFB872 7F --set8 FFB873 FF --set8 FFB874 80 --set8 FFB875 01 --set8 FFB876 7F --set8 FFB877 FF --set8 FFB878 80 --set8 FFB879 01 --set8 FFB87A 7F --set8 FFB87B FF --set8 FFB859 00 --set8 FFB87C 00 --set8 FFB87D 05 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB84C 00 --set8 FFB84D 00 --set8 FFB830 5E
 * @sweep FFFF00 0 0 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB830 5C
 * @sweep FFFF00 0 0 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB830 5D
 * @sweep FFFF00 0 0 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB830 02
 * @sweep FFFF00 0 0 --set8 000042 B8 --set8 000043 00 --set8 FFFB23 00 --set8 FFFF18 00 --set8 FFB830 FF
 * @sweep FFFF00 0 0 --set8 000010 01 --set8 000011 00 --set8 000014 00 --set8 000015 30 --set8 000018 00 --set8 000019 00 --set8 000002 00 --set8 000003 01 --set8 000028 01 --set8 000029 00 --set8 000032 00 --set8 000033 20 --set8 000000 24 --set8 000042 B8 --set8 000043 00 --set8 FFFB22 00 --set8 FFFB23 01 --set8 FFFB24 B9 --set8 FFFB25 00 --set8 FFFF18 00 --set8 FFB910 01 --set8 FFB911 04 --set8 FFB914 00 --set8 FFB915 30 --set8 FFB918 00 --set8 FFB919 00 --set8 FFB902 02 --set8 FFB903 00 --set8 FFB900 20
 * @mutant s/u) == 0x/u) != 0x/
 * @mutant s/it <= 0)/it < 0)/
 * @mutant s/it < 0;/it <= 0;/
 * @mutant s/ld == 0u/ld != 0u/
 * @mutant s/0u && (u/0u || (u/
 * @mutant s/int16_t)((apart & 0x8000u) != 0u ? 0u - apart : apart) </int16_t)((apart \& 0x8000u) == 0u ? 0u - apart : apart) </
 * @mutant s/t) < 8u/t) <= 8u/
 * @mutant s/ + 0x30u) &/ + 0x31u) \&/
 * @mutant s/ & 0xFEu) =/ \& 0xFFu) =/
 * @mutant s/== 0x5Cu) {/== 0x5Du) {/
 * @mutant s/u, 0x0D00u);/u, 0xD01u);/
 * @mutant s/== 0u &&/== 1u \&\&/
 * @mutant s/ (uint16_t)((apart & 0x8000u) != 0u ? 0u - apart / (uint16_t)((apart \& 0x8001u) != 0u ? 0u - apart /
 * @mutant s/t)((apart & 0x8000u) != 0u ? 0u - apart : apart) </t)((apart \& 0x8000u) != 1u ? 0u - apart : apart) </
 * @mutant s/t & 0x8000u) != 0u ? 0u - apart : apart) < 8/t \& 0x8000u) != 0u ? 1u - apart : apart) < 8/
 * @mutant s/ < 8u) {/ < 9u) {/
 * @mutant s/u, 2u);/u, 3u);/
 * @mutant s/u, 0x0C00u);/u, 0xC01u);/
 * @mutant s/x7Cu, 0u);/x7Cu, 1u);/
 * @mutant s/my) + 0x3/my) - 0x3/
 * @mutant s/8u) - sor/8u) + sor/
 * @mutant s/x8000u) != 0u ? 0u - apart : apart) < 8/x8000u) != 0u ? 0u + apart : apart) < 8/
 * @mutant s/^        sor1_w16(enemy + 0x30u, 0x0D00u);$//
 * @mutant s/^        sor1_w8(player + 0x7Du, 2u);$//
 * @mutant s/^        sor1_w16(enemy + 0x30u, 0x0C00u);$//
 * @mutant s/^    sor1_w8(player + 0x7Du, kind);$//
 * @mutant s/^    sor1_w16(player + 0x7Eu, held);$//
 * @mutant s/^    sor1_w8(player + 0x7Cu, 0u);$//
 * @mutant s/emy + 0x30u, 0x0D/emy + 0x32u, 0x0D/
 * @mutant s/ + 0x3Eu);/ + 0x40u);/
 * @mutant s/ + 0x4Cu);/ + 0x4Eu);/
 * @mutant s/ + 0x18u) -/ + 0x1Au) -/
 * @mutant s/ + 0x18u));/ + 0x1Au));/
 * @mutant s/ + 0x7Du, 2/ + 0x7Fu, 2/
 * @mutant s/emy + 0x30u, 0x0C/emy + 0x32u, 0x0C/
 * @mutant s/ + 0x7Du, k/ + 0x7Fu, k/
 * @mutant s/ + 0x7Eu, h/ + 0x80u, h/
 * @mutant s/ + 0x7Cu, 0/ + 0x7Eu, 0/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_enemy_seizes(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x00E7B0u, call, "sor1_enemy_seizes", 0u)
