/*
 * $0196A4 sor1_planes_send: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 00 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 00 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 01 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 02 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 03 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 04 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 05 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 06 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 07 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 08 --set8 FFFF02 00 --set8 FFFF03 02
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 09 --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 0A --set8 FFFF02 00 --set8 FFFF03 01
 * @sweep FFFF00 0 0 --set8 FFE000 00 --set8 FFE001 0B --set8 FFFF02 00 --set8 FFFF03 01
 * @mutant s/(kind \& 1u) == 0u/true/
 * @mutant s/(kind \& 2u) != 0u ||/false ||/
 * @mutant s/== 2u) {/== 3u) {/
 * @mutant s/0x96ADu, 0x74000083u/0x96ADu, 0x74020083u/
 * @mutant s/0x96ACu, 0x74020083u/0x96ACu, 0x74000083u/
 * @mutant s/0x96A8u, 0x74000083u/0x96A8u, 0x74020083u/
 * @mutant s/0x96AAu, 0x74020083u/0x96AAu, 0x74000083u/
 * @mutant s/0x8F20u, 0x93209400u, 0x96A8u/0x8F04u, 0x93209400u, 0x96A8u/
 * @mutant s/0x9500u/0x9501u/
 * @mutant s/0x977Fu/0x977Eu/
 * @mutant s/0x8F02u/0x8F04u/
 * @mutant s/0xFFEC40u, 0xFFEA00u/0xFFEA00u, 0xFFEC40u/
 * @mutant s/0xFFECE0u, 0xFFEB20u/0xFFECE0u, 0xFFEA00u/
 * @sweep FFFF00 0 0 --set8 FFEC40 40 --set8 FFEC41 00 --set8 FFEC42 00 --set8 FFEC43 00 --set8 FFEC44 11 --set8 FFEC45 11 --set8 FFEC46 22 --set8 FFEC47 22 --set8 FFEC48 00 --set8 FFEC49 00 --set8 FFECE0 60 --set8 FFECE1 00 --set8 FFECE2 00 --set8 FFECE3 00 --set8 FFECE4 33 --set8 FFECE5 33 --set8 FFECE6 44 --set8 FFECE7 44 --set8 FFECE8 00 --set8 FFECE9 00 --set8 FFEA00 00 --set8 FFEA01 00 --set8 FFEB20 61 --set8 FFEB21 00 --set8 FFEB22 00 --set8 FFEB23 01 --set8 FFEBAC 00 --set8 FFEBAD 00
 * @sweep FFFF00 0 0 --set8 FFEC40 00 --set8 FFEC41 00 --set8 FFECE0 00 --set8 FFECE1 00 --set8 FFEA00 41 --set8 FFEA01 00 --set8 FFEA02 00 --set8 FFEA03 01 --set8 FFEA04 55 --set8 FFEA05 55 --set8 FFEA06 66 --set8 FFEA07 66 --set8 FFEA8C 00 --set8 FFEA8D 00 --set8 FFEB20 00 --set8 FFEB21 00
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_planes_send();
    return true;
}

SOR1_PARITY_ENTRY(0x0196A4u, call, "sor1_planes_send", 0u)
