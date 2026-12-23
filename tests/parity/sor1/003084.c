/*
 * $003084 sor1_strike_armed: the player A0; Z clear when its state has begun anew.
 *
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 EF --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 0A --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 0B --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 0C --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 09 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 09 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 01 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 0C --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 5F --set8 FFB915 F4 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 5F --set8 FFB915 F3 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 60 --set8 FFB915 0B --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 60 --set8 FFB915 0C --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 8F --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 90 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 00 --set8 FFB911 FF --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 00 --set8 FFB911 FF --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 00 --set8 FFB911 71 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 00 --set8 FFB911 70 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 29 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 20 --set8 FFB910 01 --set8 FFB911 10 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 16 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB85E B9 --set8 FFB85F 80 --set8 FFB9D4 00 --set8 FFB830 28 --set8 FFB858 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 60 --set8 FFB815 00 --set8 FFB900 00 --set8 FFB910 01 --set8 FFB911 20 --set8 FFB914 60 --set8 FFB915 00 --set8 FFB859 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB830 28 --set8 FFB858 00 --set8 FFB810 70 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFC880 20 --set8 FFC890 70 --set8 FFC891 10 --set8 FFC894 00 --set8 FFC895 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB830 28 --set8 FFB858 00 --set8 FFB810 70 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFC900 20 --set8 FFC910 70 --set8 FFC911 10 --set8 FFC914 00 --set8 FFC915 40 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB855 10 --set8 FFB860 08 --set8 FFB830 02 --set8 FFB858 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 40 --set8 FFB818 01 --set8 FFB819 00 --set8 FFB910 01 --set8 FFB911 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB918 01 --set8 FFB919 00 --set8 FFB900 47 --setreg A0 FFFFB800
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/0x10u) == 0u/0x10u) != 0u/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/if (sor1_pick_up(player)) return true;//
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/== 0x0Au/== 0x0Cu/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/== 0x0Bu/== 0x0Cu/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/0xA7u/0xA6u/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/state = 0x48u/state = 0x4Au/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/weapon == 9u/weapon == 8u/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/+ 0x54u) != 0u/+ 0x54u) == 0u/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/weapon != 0x0Cu && //
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/state = 0x46u/state = 0x44u/
 * @mutant /sor1_strike_armed(uint32_t player/,/^}/s/state = 0x44u/state = 0x42u/
 * @mutant /bool someone_ahead/,/^}/s/- 0x0Cu/- 0x0Bu/
 * @mutant /bool someone_ahead/,/^}/s/- 0x0Cu/- 0x0Du/
 * @mutant /bool someone_ahead/,/^}/s/i < 32u/i < 31u/
 * @mutant /bool someone_ahead/,/^}/s/i < 32u/i < 33u/
 * @mutant /bool someone_ahead/,/^}/s/type == 0x16u/type == 0x17u/
 * @mutant /bool someone_ahead/,/^}/s/type == 0u ||//
 * @mutant /bool someone_ahead/,/^}/s/at < x)/at <= x)/
 * @mutant /bool someone_ahead/,/^}/s/x - at : at - x/at - x : x - at/
 * @mutant /bool someone_ahead/,/^}/s/>= 0x90u/> 0x90u/
 * @mutant /bool someone_ahead/,/^}/s/>= 0x90u/>= 0x8Fu/
 * @mutant /bool someone_ahead/,/^}/s/depth >= z/depth > z/
 * @mutant /bool someone_ahead/,/^}/s/+ 0x18u/+ 0x17u/
 * @mutant /bool someone_ahead/,/^}/s/+ 0x18u/+ 0x19u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    return sor1_strike_armed(in->a[0]) == ((ref->end.sr & 4u) == 0u);
}

SOR1_PARITY_ENTRY(0x003084u, call, "sor1_strike_armed", 0u)
