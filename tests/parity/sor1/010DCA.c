/*
 * $010DCA sor1_decimal_add: the end A6, the entry D7.
 *
 * @sweep FFFF23 0 0 --set8 FFFF23 09 --set8 FFFF24 09 --set8 FFFB01 09
 * @sweep FFFF23 0 0 --set8 FFFF23 19 --set8 FFFF24 19 --set8 FFFB01 19
 * @sweep FFFF23 0 0 --set8 FFFF23 99 --set8 FFFF24 99 --set8 FFFB01 99
 * @sweep FFFF23 0 0 --set8 FFFF23 98 --set8 FFFF24 98 --set8 FFFB01 98
 * @sweep FFFF23 0 0 --set8 FFFF23 90 --set8 FFFF24 90 --set8 FFFB01 90
 * @sweep FFFF23 0 0 --set8 FFFF23 09 --setreg A6 FFFFFF24 --setreg D7 00000000
 * @mutant s/> 9u) sum/> 10u) sum/
 * @mutant s/sum > 0x9Fu/sum > 0xFFu/
 * @mutant s/index \* 4u/index * 0u/
 */
#include "sor2_parity_entry.h"

static bool call(const replay_state_t *in, const replay_result_t *ref) {
    (void)ref;
    sor1_decimal_add(in->a[6], (uint16_t)in->d[7]);
    return true;
}

SOR1_PARITY_ENTRY(0x010DCAu, call, "sor1_decimal_add", 0u)
