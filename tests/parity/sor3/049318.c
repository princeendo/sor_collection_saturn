/*
 * @returns C
 * @try FFF60D.b=0..1 FF881E.b=0..1
 * @try FFF60D.b=0..80/80 FF881E.b=80
 * @mutant != 0u || => != 0u &&
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049318) {
    (void)in;
    return sor3_list_wait_049318() == sor3_flag(ref, 'C');
}
