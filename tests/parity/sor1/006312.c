/*
 * $006312 sor1_fall_break: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFD97C 00 --set8 FFD918 00 --set8 FFD919 60 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 00 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD930 00 --set8 FFD956 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 00 --set8 FFD918 00 --set8 FFD919 60 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 01 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD930 00 --set8 FFD956 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD918 00 --set8 FFD919 60 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 00 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD930 00 --set8 FFD956 00 --set8 FFD901 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFD918 00 --set8 FFD919 60 --set8 FFFC34 00 --set8 FFFC35 FF --set8 FFFC36 D8 --set8 FFFC37 00 --set8 FFFC38 00 --set8 FFFC39 FF --set8 FFFC3A D8 --set8 FFFC3B 10 --set8 FFD800 00 --set8 FFD810 00 --set8 FFD811 50 --set8 FFA000 00 --set8 FFD910 00 --set8 FFD911 00 --set8 FFD914 00 --set8 FFD915 00 --set8 FFD930 00 --set8 FFD956 00 --set8 FFD901 00 --set8 FFC900 00 --set8 FFFB24 D9 --set8 FFFB25 00 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFC900 01 --set8 FFC980 01 --set8 FFCA00 01 --set8 FFCA80 01 --set8 FFCB00 01 --set8 FFCB80 01 --set8 FFCC00 01 --set8 FFCC80 01 --setreg A0 FFFFD900
 * @sweep FFFF00 0 0 --set8 FFD97C 01 --set8 FFC900 00 --set8 FFD912 12 --set8 FFC912 34 --setreg A0 FFFFD900
 * @mutant s/0x7Cu) == 0u) {/0x7Cu) != 0u) {/
 * @mutant s/0xA800u/0xA000u/
 * @mutant s/^            sor1_move(object);$/            (void)object;/
 * @mutant s/object + 1u) | 1u);/object + 1u) | 0u);/
 * @mutant s/0x30u, 6u);/0x30u, 5u);/
 * @mutant s/object + 0x56u, 1u/object + 0x56u, 2u/
 * @mutant s/made, 0x0Cu/made, 0x0Du/
 * @mutant s/sor1_w16(made + i, sor1_r16(object + i))/sor1_w32(made + i, sor1_r32(object + i))/
 * @mutant s/made + 8u, 4u/made + 8u, 2u/
 * @mutant s/made + 0x56u, 4u/made + 0x56u, 3u/
 * @mutant s/^    sor1_list_leave(object);$/    (void)object;/
 * @mutant s/if (sor1_free_c900(\&made)) {/(void)sor1_free_c900(\&made); {/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_fall_break(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x006312u, call, "sor1_fall_break", 0u)
