/*
 * $00D0AC sor1_story_a_right: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 000030 00 --set8 000001 F0 --set8 000050 11 --set8 000051 11 --set8 000052 22 --set8 000053 22 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FF617C 00 --set8 FF617D 11 --set8 FF617E 00 --set8 FF617F 22 --set8 FF6180 00 --set8 FF6181 33 --set8 FF6182 00 --set8 FF6183 44
 * @sweep FFFF00 0 0 --set8 000030 00 --set8 000054 00 --set8 000055 00 --set8 FFC900 01 --set8 FFC980 6E --set8 FFCA00 6F --set8 FFCA80 01 --set8 FF7000 6E --set8 FF7080 6F
 * @sweep FFFF00 0 0 --set8 000030 01 --set8 000050 B8 --set8 000051 00 --set8 000052 B8 --set8 000053 80 --set8 000054 00 --set8 000055 04 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB910 03 --set8 FFB911 00
 * @sweep FFFF00 0 0 --set8 000030 01 --set8 000050 B8 --set8 000051 00 --set8 000052 B8 --set8 000053 80 --set8 000054 00 --set8 000055 01 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB910 03 --set8 FFB911 00
 * @sweep FFFF00 0 0 --set8 000030 01 --set8 000050 B8 --set8 000051 00 --set8 000052 B8 --set8 000053 80 --set8 000054 00 --set8 000055 00 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB910 03 --set8 FFB911 00
 * @sweep FFFF00 0 0 --set8 000030 01 --set8 000050 B8 --set8 000051 00 --set8 000052 B8 --set8 000053 80 --set8 000054 01 --set8 000055 00 --set8 FF5E00 12 --set8 FF5E01 34 --set8 FF5E02 56 --set8 FF5E03 78 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB890 02 --set8 FFB891 00 --set8 FFB910 03 --set8 FFB911 00
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) != 0u) {/
 * @mutant s/u) == 0x/u) != 0x/
 * @mutant s/ i < 0x/ i <= 0x/
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x30u) == 1u) {/
 * @mutant s/        flags_set(object, 1u);/        flags_set(object, 2u);/
 * @mutant s/_find(2u, 0x6E/_find(3u, 0x6E/
 * @mutant s/u, 0x6Eu, &/u, 0x6Fu, \&/
 * @mutant s/_find(2u, 0x6F/_find(3u, 0x6F/
 * @mutant s/u, 0x6Fu, &/u, 0x70u, \&/
 * @mutant s/x54u, 4u);/x54u, 5u);/
 * @mutant s/        state_set(object, 1u);/        state_set(object, 2u);/
 * @mutant s/== 0xFFFFu) {/== 0x10000u) {/
 * @mutant s/ = 0x50u; i/ = 0x51u; i/
 * @mutant s/ < 0x54u; i/ < 0x55u; i/
 * @mutant s/+= 2u) {/+= 3u) {/
 * @mutant s/ + 0x10u;/ + 0x11u;/
 * @mutant s/ + 0x0Au));/ + 0xBu));/
 * @mutant s/dd(0x0Au, 0/dd(0xBu, 0/
 * @mutant s/x0Au, 0x00DF0000u);/x0Au, 0xDF0001u);/
 * @mutant s/ect + i))/ect - i))/
 * @mutant s/i)) + 0x1/i)) - 0x1/
 * @mutant s/(x) + 0x0/(x) - 0x0/
 * @mutant s/^        (void)sor1_object_find(2u, 0x6Eu, &other);$//
 * @mutant s/^        sor1_w16(object + 0x50u, (uint16_t)other);$//
 * @mutant s/^        (void)sor1_object_find(2u, 0x6Fu, &other);$//
 * @mutant s/^        sor1_w16(object + 0x52u, (uint16_t)other);$//
 * @mutant s/^        sor1_w16(object + 0x54u, 4u);$//
 * @mutant s/^        sor1_w16(x, (uint16_t)(sor1_r16(x) + 0x0Au));$//
 * @mutant s/^    sor1_scroll_a_add(0x0Au, 0x00DF0000u);$//
 * @mutant s/    if (sor1_r8(object + 0x30u) == 0u) {/    if (sor1_r8(object + 0x32u) == 0u) {/
 * @mutant s/ + 0x50u, (/ + 0x52u, (/
 * @mutant s/ + 0x52u, (/ + 0x54u, (/
 * @mutant s/ + 0x54u, 4/ + 0x56u, 4/
 * @mutant s/object + 0x54u) == 0xFF/object + 0x56u) == 0xFF/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_story_a_right(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00D0ACu, call, "sor1_story_a_right", 0u)
