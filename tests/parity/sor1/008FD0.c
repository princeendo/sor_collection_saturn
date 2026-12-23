/*
 * $008FD0 sor1_opening_mode_start: no argument. No result.
 *
 * @through-waits
 * @dead $FFF600 $FFF7FF
 * @sweep FFFF00 0 0 --set8 FFF00A 00 --set8 FFF00B 00 --set8 FFF00C 00 --set8 FFFF08 11 --set8 FFFF09 11 --set8 FFFF0A 11 --set8 FFFF0B 11 --set8 FFFF0C 11 --set8 FFFF0D 11 --set8 FFFF0E 11 --set8 FFFF0F 11 --set8 FFFF10 11 --set8 FFFF11 11 --set8 FFFF12 11 --set8 FFFF13 11 --set8 FFFF14 11 --set8 FFFF15 11 --set8 FFFF16 11 --set8 FFFF17 11
 * @sweep FFFF00 0 0 --set8 FFFF02 11 --set8 FFFF03 11 --set8 FFFF04 11 --set8 FFFF05 11 --set8 FFFF22 11 --set8 FFFF25 11 --set8 FFFF26 11 --set8 FFFF27 11 --set8 FFFF2A 11 --set8 FFFF34 11 --set8 FFFF36 11 --set8 FFFF37 11 --set8 FFFF38 11 --set8 FFFF38 11 --set8 FFFF39 11 --set8 FFFF4A FF --set8 FFFF56 FF --set8 FFFFB6 FF --set8 FFFFC2 FF
 * @mutant / sor1_opening_mode_start(/,/^}/s/i < 10u/i < 9u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/i < 10u/i < 11u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0x3Fu/0x7Fu/
 * @mutant / sor1_opening_mode_start(/,/^}/s/^    sor1_opening_load();/    ;/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0x83u/0x84u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/< 0xFFFF18u/< 0xFFFF14u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/^    screen_off();/    ;/
 * @mutant / sor1_opening_mode_start(/,/^}/s/^    screen_on();/    ;/
 * @mutant / sor1_opening_mode_start(/,/^}/s/^    next_mode();/    ;/
 * @mutant / sor1_opening_mode_start(/,/^}/s/^    sor1_opening_mode();/    ;/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF06u, 2u/0xFFFF06u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF02u, 0u/0xFFFF02u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF04u, 0u/0xFFFF04u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF2Au, 0u/0xFFFF2Au, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF22u, 0u/0xFFFF22u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF25u, 0u/0xFFFF25u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF34u, 0u/0xFFFF34u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF26u, 0u/0xFFFF26u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF27u, 0u/0xFFFF27u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF36u, 0u/0xFFFF36u, 1u/
 * @mutant / sor1_opening_mode_start(/,/^}/s/0xFFFF38u, 0u/0xFFFF38u, 1u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_opening_mode_start();
    return true;
}

SOR1_PARITY_ENTRY(0x008FD0u, call, "sor1_opening_mode_start", 0u)
