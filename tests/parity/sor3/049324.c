/*
 * @returns C
 * No capture. The only caller ($049014) goes on by the carry and keeps its own registers.
 *
 * @try from 049318 FF882E.b=0..4
 * @mutant LIST_SIGN, 1u => LIST_SIGN, 2u
 * @mutant return false => return true
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049324) {
    (void)in;
    return sor3_list_wait_049324() == sor3_flag(ref, 'C');
}
