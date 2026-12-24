/*
 * $0105CC sor1_fade_in_all: callers test the count left in $FFFB0C (Z).
 *
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 01
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 02
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 03
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 04
 * @sweep FFFF00 0 0 --set8 FFFB0C 00 --set8 FFFB0D 02 --set8 FFF47E 00 --set8 FFF47F 00 --set8 FFF4FE 0E --set8 FFF4FF EE
 * @mutant s/fade_in(63u)/fade_in(62u)/
 * @mutant s/return sor1_fade_in(63u)/return (uint16_t)(sor1_fade_in(63u) + 1u)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)in;
    (void)in;
    return (sor1_fade_in_all() == 0u) == ((ref->end.sr & 4u) != 0u);
}

SOR1_PARITY_ENTRY(0x0105CCu, call, "sor1_fade_in_all", 0u)
