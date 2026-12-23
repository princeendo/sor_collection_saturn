/*
 * $00597C sor1_police_car: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 00 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 00 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 23 --set8 FFDCD3 45 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 00 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 00 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 23 --set8 FFDCD3 45 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 01 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 01 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 23 --set8 FFDCD3 45 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 01 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 01 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 23 --set8 FFDCD3 45 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 02 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 02 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 03 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 03 --set8 FFFA1C 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD90B 04 --set8 FFFA1C 00 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFDCD0 00 --set8 FFDCD1 01 --set8 FFDCD2 23 --set8 FFDCD3 45 --set8 FFD901 03 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFF422 01 --set8 FFF423 11 --set8 FFD901 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 05 --set8 FFD980 00 --set8 FFD880 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --set8 FFDCD0 00 --set8 FFDCD1 00 --set8 FFDCD2 00 --set8 FFDCD3 00 --set8 FFF422 01 --set8 FFF423 11 --set8 FFD901 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD900 05 --set8 FFD980 01 --set8 FFD880 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFE002 00 --set8 FFE003 81 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 60 --set8 FFD91F 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD981 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFE002 00 --set8 FFE003 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 60 --set8 FFD91F 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD981 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFE002 00 --set8 FFE003 7F --set8 FFD910 01 --set8 FFD911 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 60 --set8 FFD91F 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD981 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFE002 00 --set8 FFE003 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD91C 00 --set8 FFD91D 01 --set8 FFD91E 50 --set8 FFD91F 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD981 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFE002 01 --set8 FFE003 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD91C 00 --set8 FFD91D 18 --set8 FFD91E 00 --set8 FFD91F 00 --set8 FFD950 D9 --set8 FFD951 80 --set8 FFD981 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD952 00 --set8 FFD953 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 01 --set8 FFD180 01 --set8 FFD200 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 05 --set8 FFD950 B9 --set8 FFD951 00 --set8 FFB910 07 --set8 FFB911 77 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD960 00 --set8 FFD961 80 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 00 --set8 FFD927 00 --set8 FFFA44 12 --set8 FFFA45 34 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD960 00 --set8 FFD961 7F --set8 FFD918 00 --set8 FFD919 80 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 00 --set8 FFD927 00 --set8 FFFA44 12 --set8 FFFA45 34 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 06 --set8 FFD960 00 --set8 FFD961 81 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD924 00 --set8 FFD925 00 --set8 FFD926 00 --set8 FFD927 00 --set8 FFFA44 12 --set8 FFFA45 34 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 07 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD901 00 --set8 FFFA1C 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 07 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD901 00 --set8 FFFA1C 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 07 --set8 FFD952 00 --set8 FFD953 02 --set8 FFD901 00 --set8 FFFA1C 00 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 01 --set8 FFD180 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD90A 01 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD90A 02 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 08 --set8 FFD90A 03 --set8 FFD901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD90A 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD952 00 --set8 FFD953 01 --set8 FFD90A 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD952 00 --set8 FFD953 02 --set8 FFD90A 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 09 --set8 FFD952 00 --set8 FFD953 02 --set8 FFD90A 03 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 40 --set8 FFD918 00 --set8 FFD919 80 --set8 FFD100 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0A --set8 FFD90A 02 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE000 00 --set8 FFE001 10 --set8 FFE100 00 --set8 FFE101 10 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0A --set8 FFD90A 03 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFE000 00 --set8 FFE001 10 --set8 FFE100 00 --set8 FFE101 10 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0A --set8 FFD90A 03 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFE000 00 --set8 FFE001 10 --set8 FFE100 00 --set8 FFE101 10 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0B --set8 FFD954 00 --set8 FFD955 01 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0B --set8 FFD954 00 --set8 FFD955 02 --set8 FFFF02 00 --set8 FFFF03 06 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 0C --set8 FFFF02 00 --set8 FFFF03 00 --setreg A0 FFFFD900
 * @mutant / sor1_police_car(/,/^}/s/case 0u: car_start(object); break;/case 0u: car_drive(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 1u: car_drive(object); break;/case 1u: car_brake(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 2u: car_brake(object); break;/case 2u: car_shell_send(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 3u: car_shell_send(object); break;/case 3u: car_part_with(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 5u: car_part_with(object); break;/case 5u: shell_rise(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 6u: shell_rise(object); break;/case 6u: shell_burst(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 7u: shell_burst(object); break;/case 7u: shell_frame_2(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 8u: shell_frame_2(object); break;/case 8u: blast_send(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 9u: blast_send(object); break;/case 9u: blast_last(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 10u: blast_last(object); break;/case 10u: blast_wait(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 11u: blast_wait(object); break;/case 11u: blast_end(object); break;/
 * @mutant / sor1_police_car(/,/^}/s/case 12u: blast_end(object); break;/case 12u: blast_wait(object); break;/
 * @mutant s/part == 0u \&\& sor1_r32(0xFFDCD0u) != 0u/sor1_r32(0xFFDCD0u) != 0u/
 * @mutant s/^    sor1_stage_flags(object);$/    ;/
 * @mutant s/0x070A78u, 0x025Cu/0x070A78u, 0x025Du/
 * @mutant s/second ? 0x0Au : 9u/second ? 9u : 0x0Au/
 * @mutant s/sor1_patterns_add(0u);/;/
 * @mutant s/second ? 0x005A0Au : 0x005A02u/second ? 0x005A02u : 0x005A0Au/
 * @mutant s/from\[1\], 0x025Cu/from[1], 0x025Du/
 * @mutant s/STATE, from\[0\]/STATE, from[1]/
 * @mutant s/0xCEu/0xCFu/
 * @mutant s/0x005A78u/0x005A7Au/
 * @mutant s/0x1Cu, 0x18u/0x1Cu, 0x19u/
 * @mutant s/sor1_fill128(made, 0u);/sor1_fill128(made, 1u);/
 * @mutant s/made + 0x14u, 4u/made + 0x14u, 5u/
 * @mutant s/made + 0x50u, (uint16_t)object/made + 0x50u, 0u/
 * @mutant s/object + 0x50u, (uint16_t)made/object + 0x50u, 0u/
 * @mutant s/0xFFFEA000u/0xFFFEB000u/
 * @mutant s/+ 0x80u) >= (int16_t)/+ 0x80u) > (int16_t)/
 * @mutant s/0xAEu/0xAFu/
 * @mutant s/0x52u, 0x14u/0x52u, 0x15u/
 * @mutant s/bits_clear(sor1_r16(object + 0x50u), 4u)/bits_clear(sor1_r16(object + 0x50u), 8u)/
 * @mutant s/0xFFF0u);/0xFFF1u);/
 * @mutant s/- 0x20u));/- 0x1Fu));/
 * @mutant s/0xFFFCu);/0xFFFBu);/
 * @mutant s/0x24u, 0xFFFDu/0x24u, 0xFFFEu/
 * @mutant s/+ 0x50u) + 0x10u)/+ 0x50u) + 0x14u)/
 * @mutant s/< sor1_r16(object + 0x18u)) return/<= sor1_r16(object + 0x18u)) return/
 * @mutant s/0x52u, 0x0Cu/0x52u, 0x0Du/
 * @mutant s/0xFFFA44u, 0u/0xFFFA44u, 1u/
 * @mutant s/made + 0x52u, 6u/made + 0x52u, 7u/
 * @mutant s/made + 0x54u, 0x3Cu/made + 0x54u, 0x3Du/
 * @mutant s/0xCDu : 0xA9u/0xA9u : 0xCDu/
 * @mutant s/>= 2u) bits_clear/>= 3u) bits_clear/
 * @mutant s/made + 0x52u, 0x40u/made + 0x52u, 0x41u/
 * @mutant s/>= 3u) sor1_object_clear/>= 2u) sor1_object_clear/
 * @mutant s/== 6u) add16(0xFFE100u/== 5u) add16(0xFFE100u/
 * @mutant s/0xFFE100u, 1u/0xFFE100u, 2u/
 * @mutant s/0xFFE000u, 4u/0xFFE000u, 5u/
 * @mutant s/^    if (!count16(object + 0x54u)) return;/    if (count16(object + 0x54u)) return;/
 * @mutant s/if (sor1_r8(object + 0x0Au) < 3u) return;/;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_police_car(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00597Cu, call, "sor1_police_car", 0u)
