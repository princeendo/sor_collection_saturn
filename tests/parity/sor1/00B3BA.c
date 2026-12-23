/*
 * $00B3BA sor1_stack: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 90 --set8 FFD918 01 --set8 FFD919 23 --set8 FFD910 00 --set8 FFD911 50 --set8 FFD914 00 --set8 FFD915 60 --set8 FFFF18 01 --set8 FFC880 00 --set8 FFC800 00 --set8 FFC780 00 --set8 FFC700 00 --set8 FFC680 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 90 --set8 FFD918 01 --set8 FFD919 23 --set8 FFFF18 01 --set8 FFB900 00 --set8 FFB980 00 --set8 FFBA00 00 --set8 FFBA80 00 --set8 FFBB00 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 00 --set8 FFD901 00 --set8 FFFF18 01 --set8 FFB900 20 --set8 FFB980 20 --set8 FFBA00 20 --set8 FFBA80 20 --set8 FFBB00 20 --set8 FFBB80 20 --set8 FFBC00 20 --set8 FFBC80 20 --set8 FFBD00 20 --set8 FFBD80 20 --set8 FFBE00 20 --set8 FFBE80 20 --set8 FFBF00 20 --set8 FFBF80 20 --set8 FFC000 20 --set8 FFC080 20 --set8 FFC100 20 --set8 FFC180 20 --set8 FFC200 20 --set8 FFC280 20 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 04 --set8 FFD950 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 00 --set8 FFD910 01 --set8 FFD911 21 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 01 --set8 FFD910 01 --set8 FFD911 21 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 01 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 00 --set8 FFD910 01 --set8 FFD911 20 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 00 --set8 FFD910 80 --set8 FFD911 10 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 02 --set8 FFD910 01 --set8 FFD911 21 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 02 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 04 --set8 FFD910 01 --set8 FFD911 21 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 06 --set8 FFD910 01 --set8 FFD911 21 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 03 --set8 FFD931 80 --set8 FFD910 01 --set8 FFD911 00 --set8 FFD942 B8 --set8 FFD943 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB930 02 --set8 FFB931 00 --set8 FFB901 FF --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 01 --set8 FFD950 01 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 01 --set8 FFD950 01 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 01 --set8 FFD950 02 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 01 --set8 FFD950 02 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 04 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 FB --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 01 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 FB --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 FB --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 00 --set8 FFD950 02 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 08 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 FB --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 08 --set8 FFD950 01 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 08 --set8 FFD950 01 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 08 --set8 FFD950 02 --set8 FFD940 00 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD930 02 --set8 FFD931 08 --set8 FFD950 02 --set8 FFD940 02 --set8 FFD93E B9 --set8 FFD93F 00 --set8 FFD901 09 --set8 FFD924 00 --set8 FFD925 01 --set8 FFB901 00 --set8 FFB931 00 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --setreg A0 FFFFD900
 * @mutant s/-- != 0u/-- == 0u/
 * @mutant s/ left != 0u ? / left == 0u ? /
 * @mutant s/& 4u) == 0u) {/\& 4u) != 0u) {/
 * @mutant s/(x > (i/(x >= (i/
 * @mutant s/& 2u) == 0u) r/\& 2u) != 0u) r/
 * @mutant s/& 8u) == 0u) {/\& 8u) != 0u) {/
 * @mutant s/& 4u) == 0u) r/\& 4u) != 0u) r/
 * @mutant s/(left != 0u) {/(left == 0u) {/
 * @mutant s/st == 0u/st != 0u/
 * @mutant s/st != 0u/st == 0u/
 * @mutant s/t, 0x026F7Au, 0/t, 0x26F7Bu, 0/
 * @mutant s/u, 0x6578u); /u, 0x6579u); /
 * @mutant s/ - 0x12u);/ - 0x13u);/
 * @mutant s/t, 0x49u);/t, 0x4Au);/
 * @mutant s/ = 5u; l/ = 6u; l/
 * @mutant s/!= 0u;) /!= 1u;) /
 * @mutant s/e, 0x54u);/e, 0x55u);/
 * @mutant s/e, 0x48u);/e, 0x49u);/
 * @mutant s/ - 0x10u);/ - 0x11u);/
 * @mutant s/u, 0x100u);/u, 0x101u);/
 * @mutant s/!= 0u ? /!= 1u ? /
 * @mutant s/ \* 0x10u) :/ * 0x11u) :/
 * @mutant s/ : 0x40u);/ : 0x41u);/
 * @mutant s/ct + 0x30u, 0x300u);/ct + 0x30u, 0x301u);/
 * @mutant s/ + 0x31u) & 4u) == 0u) {/ + 0x31u) \& 5u) == 0u) {/
 * @mutant s/& 4u) == 0u) {/\& 4u) == 1u) {/
 * @mutant s/ - 0x20u);/ - 0x21u);/
 * @mutant s/ + 0x10u)) / + 0x11u)) /
 * @mutant s/t, 4u);/t, 5u);/
 * @mutant s/r, 1u);/r, 2u);/
 * @mutant s/ & 2u) =/ \& 3u) =/
 * @mutant s/& 2u) == 0u) return;/\& 2u) == 1u) return;/
 * @mutant s/r, 4u);/r, 5u);/
 * @mutant s/ & 8u) =/ \& 9u) =/
 * @mutant s/& 8u) == 0u) {/\& 8u) == 1u) {/
 * @mutant s/ + 0x31u) & 4u) == 0u) ret/ + 0x31u) \& 5u) == 0u) ret/
 * @mutant s/& 4u) == 0u) return;/\& 4u) == 1u) return;/
 * @mutant s/ted(object, 8u);/ted(object, 9u);/
 * @mutant s/u, 0xFFFFu);/u, 0x10000u);/
 * @mutant s/ue(0xCAu);/ue(0xCBu);/
 * @mutant s/ - 1u), / - 2u), /
 * @mutant s/ft != 0u) {/ft != 1u) {/
 * @mutant s/st == 0u) retu/st == 1u) retu/
 * @mutant s/t, 0x80u);/t, 0x81u);/
 * @mutant s/st != 0u) {/st != 1u) {/
 * @mutant s/k, 2u);/k, 3u);/
 * @mutant s/off(object, 8u);/off(object, 9u);/
 * @mutant s/u, 0x400u);/u, 0x401u);/
 * @mutant s/8u) - 0x1/8u) + 0x1/
 * @mutant s/ght - 0x1/ght + 0x1/
 * @mutant s/0u) - 0x2/0u) + 0x2/
 * @mutant s/u)) + 0x1/u)) - 0x1/
 * @mutant s/ack + 0x3/ack - 0x3/
 * @mutant s/0u) - 1u)/0u) + 1u)/
 * @mutant s/^    sor1_w8(object + 0x31u, before | bit);$//
 * @mutant s/^    (void)sor1_aim(object);$//
 * @mutant s/^        sor1_w8(made, 0x54u);$//
 * @mutant s/^        sor1_place_copy(object, made);$//
 * @mutant s/^        sor1_w16(made + 0x18u, height);$//
 * @mutant s/^        sor1_w8(made + 0x40u, left);$//
 * @mutant s/^        sor1_w16(made + 0x3Eu, (uint16_t)object);$//
 * @mutant s/^        sor1_w16(made + 0x30u, 0x100u);$//
 * @mutant s/^        sor1_w8(made + 0x50u, left != 0u ? (uint8_t)(left \* 0x10u) : 0x40u);$//
 * @mutant s/^    sor1_w16(object + 0x30u, 0x300u);$//
 * @mutant s/^        sor1_w16(object + 0x24u, 0xFFFFu);$//
 * @mutant s/^        sor1_sound_queue(0xCAu);$//
 * @mutant s/^    sor1_w8(object + 0x50u, left);$//
 * @mutant s/^        sor1_move_height(object);$//
 * @mutant s/^        sor1_object_clear(object);$//
 * @mutant s/^    sor1_w16(object + 0x30u, 0x400u);$//
 * @mutant s/ + 0x30u)) / + 0x32u)) /
 * @mutant s/ + 0x31u);/ + 0x33u);/
 * @mutant s/ + 0x31u, b/ + 0x33u, b/
 * @mutant s/ + 0x18u) -/ + 0x1Au) -/
 * @mutant s/ + 0x18u, h/ + 0x1Au, h/
 * @mutant s/ + 0x40u, l/ + 0x42u, l/
 * @mutant s/ + 0x3Eu, (/ + 0x40u, (/
 * @mutant s/ade + 0x30u, 0x10/ade + 0x32u, 0x10/
 * @mutant s/ade + 0x50u, left/ade + 0x52u, left/
 * @mutant s/ect + 0x30u, 0x30/ect + 0x32u, 0x30/
 * @mutant s/her = 0xFF0000u | sor1_r16(object + 0x3Eu);/her = 0xFF0000u | sor1_r16(object + 0x40u);/
 * @mutant s/ect + 0x31u) & 4u/ect + 0x33u) \& 4u/
 * @mutant s/ + 0x10u) -/ + 0x12u) -/
 * @mutant s/ + 0x42u)) / + 0x44u)) /
 * @mutant s/ect + 0x31u) & 2u/ect + 0x33u) \& 2u/
 * @mutant s/ack = 0xFF0000u | sor1_r16(object + 0x3Eu);/ack = 0xFF0000u | sor1_r16(object + 0x40u);/
 * @mutant s/ect + 0x31u) & 8u/ect + 0x33u) \& 8u/
 * @mutant s/ack + 0x31u) & 4u/ack + 0x33u) \& 4u/
 * @mutant s/ + 0x24u, 0/ + 0x26u, 0/
 * @mutant s/ + 0x50u) -/ + 0x52u) -/
 * @mutant s/ + 0x40u);/ + 0x42u);/
 * @mutant s/ect + 0x50u, left/ect + 0x52u, left/
 * @mutant s/ect + 0x30u, 0x40/ect + 0x32u, 0x40/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_stack(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B3BAu, call, "sor1_stack", 0u)
