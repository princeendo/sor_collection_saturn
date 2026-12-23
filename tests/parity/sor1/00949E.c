/*
 * $00949E sor1_enemies_beat: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 00 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 01 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 02 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 00 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 01 --set8 FFB90F 00 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 80 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 7F --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 06 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 07 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 08 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 28 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 00 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 00 --set8 FFB87D 00 --set8 FFB8FD 00
 * @sweep FFFF00 0 0 --set8 FFB900 20 --set8 FFB901 00 --set8 FFB90E 00 --set8 FFB90F 01 --set8 FFB948 00 --set8 FFB930 01 --set8 FFB937 00 --set8 FFB800 01 --set8 FFB880 01 --set8 FFB87D 00 --set8 FFB8FD 00 --set8 FFC880 20 --set8 FFC881 00 --set8 FFC88E 00 --set8 FFC88F 01 --set8 FFC8B0 01 --set8 FFC8C8 00
 * @mutant s/if (sor1_r8(0xFFB800u) != 0u) //
 * @mutant s/if (sor1_r8(0xFFB880u) != 0u) //
 * @mutant s/0x000Cu);$/0x000Au);/
 * @mutant s/(enemy + 1u) \& 1u/(enemy + 1u) \& 3u/
 * @mutant s/ || sor1_r16(enemy + 0x0Eu) == 0u//
 * @mutant s/sor1_not_enemy(type) || //
 * @mutant s/\& 0x80u) != 0u || sor1_r8(enemy/\& 0xC0u) != 0u || sor1_r8(enemy/
 * @mutant s/ || sor1_r8(enemy + 0x30u) == 6u//
 * @mutant s/0x37u) | 2u);/0x37u) | 1u);/
 * @mutant s/0xFFFFu);$/0u);/
 * @mutant s/0x0300u);/0x0400u);/
 * @mutant s/enemy < 0xFFC900u/enemy < 0xFFC880u/
 * @mutant s/type == 0u || (sor1_r8(enemy + 1u) \& 1u) != 0u || /type == 0u || /
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_enemies_beat();
    return true;
}

SOR1_PARITY_ENTRY(0x00949Eu, call, "sor1_enemies_beat", 0u)
