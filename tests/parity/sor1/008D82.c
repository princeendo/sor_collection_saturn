/*
 * $008D82 sor1_ending_fade: no argument, no result.
 *
 * @sweep FFFF00 0 0 --set8 FFF91C 02 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 00 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 00 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 00 --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 00 --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 02 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 02 --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 02 --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 08 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 08 --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 08 --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0A --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0A --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0A --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0C --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0C --set8 FFF90C 00 --set8 FFF90D 01 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 01 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 0C --set8 FFF90C 00 --set8 FFF90D 02 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @sweep FFFF00 0 0 --set8 FFF91C 00 --set8 FFF91D 04 --set8 FFF91E 00 --set8 FFF91F 00 --set8 FFF90C 00 --set8 FFF90D 00 --set8 FFF910 00 --set8 FFF911 16 --set8 FFFA01 00
 * @mutant s/left != 0u) return/left == 0u) return/
 * @mutant s/level >= 12u/level > 12u/
 * @mutant s/0x0EEEu/0x0EECu/
 * @mutant s/WAIT + 1u)/WAIT)/
 * @mutant s/level - 2u/level/
 * @mutant s/+ 1u) \* 10u/+ 0u) * 10u/
 * @mutant s/^        next_step();/        ;/
 * @mutant s/^    sor1_palette_load(table + sor1_be16(sor1_data(own/    (void)(table + sor1_be16(sor1_data(own/
 * @mutant s/^    sor1_palette_load(table + sor1_be16(sor1_data(shared/    (void)(table + sor1_be16(sor1_data(shared/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    (void)in;
    sor1_ending_fade();
    return true;
}

SOR1_PARITY_ENTRY(0x008D82u, call, "sor1_ending_fade", 0u)
