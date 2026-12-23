/*
 * $000CC0 sor1_script_place: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 FF --set8 FF7C01 FF --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 FF --set8 FF7C01 FE --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01 --set8 FF7C08 20 --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 A1 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01 --set8 FF7C08 20 --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 A1 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01 --set8 FF7C08 20 --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 02 --set8 FF7C08 21 --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 02 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 02 --set8 FF7C08 21 --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 03 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 A4 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 03 --set8 FF7C08 2A --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 0D
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 02 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 01 --set8 FF7C02 A4 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 03 --set8 FF7C08 2A --set8 FF7C09 01 --set8 FF7C0A 02 --set8 FF7C0B 03 --set8 FF7C0C 45 --set8 FF7C0D 0D
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 01 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 44 --set8 FF7C07 01 --set8 FFB900 00 --set8 FFB901 44 --set8 FFB902 00 --set8 FFB903 00
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 A1 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 02
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 20 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 1F --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 2A --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 0D
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 2B --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 A4 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 03
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 7F --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 00
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 03 --set8 FFFF02 00 --set8 FFFF03 01 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 AF --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 00
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 03 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 04 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 05 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 06 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @sweep FFFF00 0 0 --set8 FFFC14 00 --set8 FFFC15 FF --set8 FFFC16 7C --set8 FFFC17 00 --set8 FFFB12 05 --set8 FFFB13 00 --set8 FFFB5B 01 --set8 FFFF38 01 --set8 FFFF02 00 --set8 FFFF03 07 --set8 FFFB1E 00 --set8 FFFB1F FF --set8 FF7C00 00 --set8 FF7C01 00 --set8 FF7C02 21 --set8 FF7C03 01 --set8 FF7C04 02 --set8 FF7C05 03 --set8 FF7C06 45 --set8 FF7C07 01
 * @unreplayable
 * @mutant s/ft >= 0;/ft > 0;/
 * @mutant s/)) || ((/)) \&\& ((/
 * @mutant s/x80u) != 0u &&/x80u) == 0u \&\&/
 * @mutant s/0u && !b/0u || !b/
 * @mutant s/E) == 4u/E) != 4u/
 * @mutant s/E) != 6u/E) == 6u/
 * @mutant s/u) < 0x/u) <= 0x/
 * @mutant s/D) == 3u/D) != 3u/
 * @mutant s/u) > so/u) >= so/
 * @mutant s/    row += 2u;/    row += 3u;/
 * @mutant s/ind & 0x80u) != 0/ind \& 0x81u) != 0/
 * @mutant s/!= 0u &&/!= 1u \&\&/
 * @mutant s/ & 0x7Fu);/ \& 0x80u);/
 * @mutant s/ & 0xFF00u) |/ \& 0xFF01u) |/
 * @mutant s/ = 0x88u;/ = 0x89u;/
 * @mutant s/== 4u) s/== 5u) s/
 * @mutant s/ | 0x10u);/ | 0x11u);/
 * @mutant s/!= 6u) (/!= 7u) (/
 * @mutant s/ & 0x7Fu) -/ \& 0x80u) -/
 * @mutant s/ - 0x20u) </ - 0x21u) </
 * @mutant s/ < 0x0Bu) {/ < 0xCu) {/
 * @mutant s/ | 0x08u);/ | 0x9u);/
 * @mutant s/FT) + 1u));/FT) + 2u));/
 * @mutant s/== 3u; }/== 4u; }/
 * @mutant s/ & 3u) >/ \& 4u) >/
 * @mutant s/r8(row + 5u)) |/r8(row - 5u)) |/
 * @mutant s/row + 1u)/row - 1u)/
 * @mutant s/row + 2u)/row - 2u)/
 * @mutant s/row + 3u)/row - 3u)/
 * @mutant s/r8(row + 4u)));/r8(row - 4u)));/
 * @mutant s/r8(row + 5u));/r8(row - 5u));/
 * @mutant s/4u) sor1_w8(object + 1u, sor1_r8(object/4u) sor1_w8(object - 1u, sor1_r8(object/
 * @mutant s/r8(object + 1u) | 0x1/r8(object - 1u) | 0x1/
 * @mutant s/Fu) - 0x2/Fu) + 0x2/
 * @mutant s/    sor1_w8(object + 1u, sor1_r8(object/    sor1_w8(object - 1u, sor1_r8(object/
 * @mutant s/r8(object + 1u) | 0x0/r8(object - 1u) | 0x0/
 * @mutant s/FT) + 1u)/FT) - 1u)/
 * @mutant s/^        sor1_w8(object, kind & 0x7Fu);$//
 * @mutant s/^        sor1_w8(object + 0x40u, sor1_r8(row + 1u));$//
 * @mutant s/^        sor1_w8(object + 0x41u, sor1_r8(row + 2u));$//
 * @mutant s/^        sor1_w8(object + 0x49u, sor1_r8(row + 3u));$//
 * @mutant s/^        sor1_w16(object + 0x10u, (uint16_t)((sor1_r16(0xFFFB12u) & 0xFF00u) | sor1_r8(row + 4u)));$//
 * @mutant s/^        sor1_w8(object + 0x15u, sor1_r8(row + 5u));$//
 * @mutant s/^        sor1_w16(object + 0x18u, height);$//
 * @mutant s/^            sor1_w8(object + 1u, sor1_r8(object + 1u) | 0x08u);$//
 * @mutant s/^            sor1_w16(LEFT, (uint16_t)(sor1_r16(LEFT) + 1u));$//
 * @mutant s/ + 5u)) / + 7u)) /
 * @mutant s/ + 0x40u, s/ + 0x42u, s/
 * @mutant s/row + 1u));/row + 3u));/
 * @mutant s/ + 0x41u, s/ + 0x43u, s/
 * @mutant s/row + 2u));/row + 4u));/
 * @mutant s/ + 0x49u, s/ + 0x4Bu, s/
 * @mutant s/ + 3u));/ + 5u));/
 * @mutant s/1_w16(object + 0x10u, (uint16_t)((s/1_w16(object + 0x12u, (uint16_t)((s/
 * @mutant s/16(0xFFFB12u) &/16(0xFFFB14u) \&/
 * @mutant s/ + 4u)))/ + 6u)))/
 * @mutant s/ + 0x15u, s/ + 0x17u, s/
 * @mutant s/ + 5u));/ + 7u));/
 * @mutant s/4u) sor1_w8(object + 1u, sor1_r8(object + 1u/4u) sor1_w8(object + 3u, sor1_r8(object + 1u/
 * @mutant s/object + 1u) | 0x10u/object + 3u) | 0x10u/
 * @mutant s/ + 0x18u, h/ + 0x1Au, h/
 * @mutant s/    sor1_w8(object + 1u, sor1_r8(object + 1u/    sor1_w8(object + 3u, sor1_r8(object + 1u/
 * @mutant s/object + 1u) | 0x08u/object + 3u) | 0x08u/
 * @mutant s/r8(0xFFFB5Bu); /r8(0xFFFB5Du); /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_script_place();
    return true;
}

SOR1_PARITY_ENTRY(0x000CC0u, call, "sor1_script_place", 0u)
