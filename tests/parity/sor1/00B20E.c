/*
 * $00B20E sor1_move: the object A0. No result.
 *
 * @sweep FFFF00 0 0 --set8 FFB810 01 --set8 FFB811 00 --set8 FFB812 00 --set8 FFB813 00 --set8 FFB814 00 --set8 FFB815 20 --set8 FFB816 00 --set8 FFB817 00 --set8 FFB818 FF --set8 FFB819 F0 --set8 FFB81A 00 --set8 FFB81B 00 --set8 FFB81C 00 --set8 FFB81D 01 --set8 FFB81E 80 --set8 FFB81F 00 --set8 FFB820 00 --set8 FFB821 02 --set8 FFB822 40 --set8 FFB823 00 --set8 FFB824 FF --set8 FFB825 FE --set8 FFB826 80 --set8 FFB827 00 --setreg A0 FFFFB800
 * @sweep FFFF00 0 0 --set8 FFB890 01 --set8 FFB891 00 --set8 FFB892 00 --set8 FFB893 00 --set8 FFB894 00 --set8 FFB895 20 --set8 FFB896 00 --set8 FFB897 00 --set8 FFB898 FF --set8 FFB899 F0 --set8 FFB89A 00 --set8 FFB89B 00 --set8 FFB89C 00 --set8 FFB89D 01 --set8 FFB89E 80 --set8 FFB89F 00 --set8 FFB8A0 00 --set8 FFB8A1 02 --set8 FFB8A2 40 --set8 FFB8A3 00 --set8 FFB8A4 FF --set8 FFB8A5 FE --set8 FFB8A6 80 --set8 FFB8A7 00 --setreg A0 FFFFB880
 * @mutant s/+ sor1_r32(object + 0x1Cu)/+ sor1_r32(object + 0x20u)/
 * @mutant s/+ sor1_r32(object + 0x20u)/- sor1_r32(object + 0x20u)/
 * @mutant s/    sor1_move_height(object);/    ;/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_move(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00B20Eu, call, "sor1_move", 0u)
