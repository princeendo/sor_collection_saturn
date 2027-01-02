/*
 * @returns C
 * No capture. The only caller ($049014) goes on by the carry and keeps its own registers.
 *
 * @try from 049318 FF882E.b=0..3
 * @try from 049318 FF882E.b=80
 * @mutant != 0u => == 0u
 */
#include "sor3_b021.h"
#include "sor3_spec.h"

SOR3_SPEC(049330) {
    (void)in;
    return sor3_list_wait_049330() == sor3_flag(ref, 'C');
}
