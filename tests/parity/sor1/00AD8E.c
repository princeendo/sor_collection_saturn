/*
 * $00AD8E sor1_objects_frame: no argument. The result is the object drawn last (A0),
 * or $FFDA00 when none is drawn: the sweep that clears $FFB800 to $FFD980 empties most
 * captures of objects.
 *
 * @through-waits
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 15 --set8 FFFFA1 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 18 --set8 FFFFA1 00
 * @sweep FFFF00 0 0 --set8 FFFF00 00 --set8 FFFF01 14 --set8 FFFFA1 00 --set8 FFE000 00 --set8 FFE001 01 --set8 FFE100 00 --set8 FFE101 01
 * @sweep FFFF00 0 0 --set8 FFFC04 11 --set8 FFFC05 22 --set8 FFFC06 33 --set8 FFFC07 44 --set8 FFFC08 55 --set8 FFFC09 66 --set8 FFFC0A 77 --set8 FFFC0B 88
 * @sweep FFFF00 0 0 --set8 FFFA04 00 --set8 FFFA1B FF --set8 FFFA75 55 --set8 FFFB56 12 --set8 FFFB57 34
 * @sweep FFFF00 0 0 --set8 FFFA04 01 --set8 FFFA1B FF --set8 FFFA75 55 --set8 FFFB56 12 --set8 FFFB57 34
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 43
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 43 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 40
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 80 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 40
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 80 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 80 --set8 FFB994 00 --set8 FFB995 40
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 80 --set8 FFB994 00 --set8 FFB995 40
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 40
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 40 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 41 --set8 FFBA00 02 --set8 FFBA01 00 --set8 FFBA14 00 --set8 FFBA15 42
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 42 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 40 --set8 FFBA00 02 --set8 FFBA01 00 --set8 FFBA14 00 --set8 FFBA15 41
 * @sweep FFFF00 0 0 --set8 FFB900 02 --set8 FFB901 80 --set8 FFB914 00 --set8 FFB915 41 --set8 FFB980 02 --set8 FFB981 00 --set8 FFB994 00 --set8 FFB995 41 --set8 FFBA00 02 --set8 FFBA01 00 --set8 FFBA14 00 --set8 FFBA15 42 --set8 FFBA80 02 --set8 FFBA81 80 --set8 FFBA94 00 --set8 FFBA95 40
 * @sweep FFFF00 0 0 --set8 FFD880 02 --set8 FFD881 00 --set8 FFD894 00 --set8 FFD895 10 --set8 FFB814 FF --set8 FFB815 F0 --set8 FFB894 FF --set8 FFB895 F0 --set8 FFFA1A 00
 * @sweep FFFF00 0 0 --set8 FFD980 02 --set8 FFD981 00 --set8 FFD994 00 --set8 FFD995 10
 * @sweep FFFF00 0 0 --set8 FFFA1A 01 --set8 FFFA1B 00 --set8 FFFF18 03 --set8 FFE02E 00 --set8 FFE02F 00 --set8 FFB810 50 --set8 FFB859 02 --set8 FFB890 50 --set8 FFB8CB 00 --set8 FFB8D9 00 --set8 FFB900 58 --set8 FFB901 01 --set8 FFB902 00 --set8 FFB903 00 --set8 FFB905 02 --set8 FFB906 DD --set8 FFB907 70 --set8 FFB910 02 --set8 FFB930 01 --set8 FFB956 01 --set8 FFB966 00 --set8 FFB967 00 --set8 FFB96C 00 --set8 FFB974 00 --set8 FFFA53 00 --setreg D2 0
 * @sweep FFFF00 0 0 --set8 FFE9E0 00 --set8 FFE9E1 02 --set8 FFE9E2 B9 --set8 FFE9E3 00 --set8 FFB900 02 --set8 FFB901 00 --set8 FFB914 00 --set8 FFB915 40
 * @sweep FFFF00 0 0 --set8 FFB800 00 --set8 FFB880 00 --set8 FFB900 00 --set8 FFB980 00 --set8 FFBA00 00 --set8 FFBA80 00 --set8 FFBB00 00 --set8 FFBB80 00 --set8 FFBC00 00 --set8 FFBC80 00 --set8 FFBD00 00 --set8 FFBD80 00 --set8 FFBE00 00 --set8 FFBE80 00 --set8 FFBF00 00 --set8 FFBF80 00 --set8 FFC000 00 --set8 FFC900 00 --set8 FFC980 00 --set8 FFCA00 00 --set8 FFCA80 00 --set8 FFCB00 00 --set8 FFCB80 00 --set8 FFCC00 00 --set8 FFCC80 00 --set8 FFCD00 00 --set8 FFD100 00 --set8 FFD180 00 --set8 FFD200 00 --set8 FFD980 00 --set8 FFC9B0 00 --set8 FFCA30 00
 * @sweep FFFF00 0 0 --set8 FFB800 01 --set8 FFB880 00 --set8 FFB888 00 --set8 FFB889 00 --set8 FFB859 02 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB814 00 --set8 FFB815 00 --set8 FFFA1A 01 --set8 FFFA73 00 --set8 FFFA56 00 --set8 FFA00E 11 --set8 FFA00F 11 --set8 FFA010 21 --set8 FFA011 11 --set8 FFFC34 00 --set8 FFFC35 01 --set8 FFFC36 9C --set8 FFFC37 22 --set8 FFFC38 00 --set8 FFFC39 01 --set8 FFFC3A 9C --set8 FFFC3B 28
 * @sweep FFFF00 0 0 --set8 FFFFA1 00 --set8 FFFF18 03 --set8 FFFA1A 00 --set8 FFFA1B 00 --set8 FFB830 02 --set8 FFB834 00 --set8 FFB84B 00 --set8 FFB859 00 --set8 FFB8B0 02 --set8 FFB8B4 00 --set8 FFB8CB 00 --set8 FFB8D9 00 --set8 FFB800 00 --set8 FFB808 00 --set8 FFB809 00 --set8 FFB880 00 --set8 FFB888 00 --set8 FFB889 00
 * @mutant s/58_step(object, sor1_left_d2)/58_step(object, 0u)/
 * @mutant s/0xFFFA75u, 0u/0xFFFA75u, 1u/
 * @mutant s/0xFFFB56u, 0xFB72u/0xFFFB56u, 0xFB70u/
 * @mutant s/mode == 0x14u/mode == 0x15u/
 * @mutant s/mode == 0x16u/mode == 0x18u/
 * @mutant s/^        sor1_player_blows();/        ;/
 * @mutant s/^        sor1_planes_step();/        ;/
 * @mutant s/^    sor1_players_push_out();/    ;/
 * @mutant s/^    sor1_players_edges();/    ;/
 * @mutant s/0xFFB854u, sor1_r16(0xFFFC04u)/0xFFB854u, sor1_r16(0xFFFC08u)/
 * @mutant s/0xFFB8D4u, sor1_r16(0xFFFC08u)/0xFFB8D4u, sor1_r16(0xFFFC04u)/
 * @mutant s/0xFFFA47u, sor1_r8(0xFFFC05u)/0xFFFA47u, sor1_r8(0xFFFC04u)/
 * @mutant s/0xFFFA48u, sor1_r8(0xFFFC09u)/0xFFFA48u, sor1_r8(0xFFFC08u)/
 * @mutant s/^    sor1_draw_list_add(PLAYER_1);/    ;/
 * @mutant s/^    sor1_draw_list_add(PLAYER_2);/    ;/
 * @mutant s/66u \* OBJECT/65u * OBJECT/
 * @mutant s/66u \* OBJECT/68u * OBJECT/
 * @mutant s/0xFEu);$/0xFFu);/
 * @mutant s/0xFFFA03u, 0x4Fu/0xFFFA03u, 0x4Eu/
 * @mutant s/0xFFFA03u, 0x4Du/0xFFFA03u, 0x4Fu/
 * @mutant s/0xFFFA02u, 2u/0xFFFA02u, 0u/
 * @mutant s/0xFFFA02u, 0u/0xFFFA02u, 1u/
 * @mutant s/next += 16u/next += 8u/
 * @mutant s/0x00AF36u/0x00AF38u/
 * @mutant s/^        sor1_draw_list_add(object);/        ;/
 * @mutant s/^    sor1_companion(object);/    ;/
 * @mutant s/LISTS_LAST; list >= LISTS/LISTS_LAST - LIST; list >= LISTS/
 * @mutant s/^    sor1_w32(0xFF0000u | sor1_r16(0xFFFB04u), 0u);/    ;/
 * @mutant s/drawn = 0xFF0000u | sor1_r16(at);/drawn = 0xFF0000u | sor1_r16(list + 2u);/
 * @mutant s/return sprites_build(end);/return sprites_build(end - OBJECT);/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    sor1_left_d2 = (uint16_t)in->d[2];
    return sor1_objects_frame() == (ref->end.a[0] & 0xFFFFFFu);
}

SOR1_PARITY_ENTRY(0x00AD8Eu, call, "sor1_objects_frame", 0u)
