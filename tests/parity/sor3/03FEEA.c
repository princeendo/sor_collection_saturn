/*
 * No capture; the only caller ($03F8E4) sets D0, D1 and A1 anew after it and A2 before it is read.
 *
 * @try from 03B68A FF8880.w=0..140/40
 * @try from 03B68A FF8880.w=3F..41
 * @try from 03B68A FF8880.w=101
 * @mutant != 0x100u => != 0x140u
 * @mutant place >> 6 => place >> 5
 * @mutant 0xFFFA60u => 0xFFFA40u
 */
#include "sor3_b019.h"
#include "sor3_spec.h"

SOR3_SPEC(03FEEA) {
    (void)in, (void)ref;
    sor3_stage_colours_03FEEA();
    return true;
}
