/*
 * $00A56C sor1_screen_place: the object A0. No result.
 *
 * @sweep FFB801 0 0 --set8 FFB801 02 --setreg A0 FFB800
 * @sweep FFB801 0 0 --set8 FFB801 00 --set8 FFB814 FF --set8 FFB815 01 --setreg A0 FFB800
 * @mutant s/(int16_t)sor1_r16(object + 0x14u) >> 1/sor1_r16(object + 0x14u) >> 1/
 * @mutant s/1u) \& 2u/1u) \& 4u/
 * @mutant s/0x80u - sor1_r16(0xFFE00Eu)/0x81u - sor1_r16(0xFFE00Eu)/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_screen_place(in->a[0]);
    return true;
}

SOR1_PARITY_ENTRY(0x00A56Cu, call, "sor1_screen_place", 0u)
